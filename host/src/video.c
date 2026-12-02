/* Movie playback straight from the game's WebM (VP9 + Opus) with FFmpeg: no conversion step. One movie at a time.
 *   nx.videoOpen(path)  -> {width, height, duration, audio} or null. The soundtrack is decoded whole at open (33 s of the
 *                          intro is ~12 MB of float PCM) into a mixer sound: `audio` is its id for nx.audio.play (0 = none).
 *   nx.videoFrame(t)    -> the surface holding the frame due at t seconds (a new handle on the same surface each time it
 *                          changed), undefined when the frame on screen is still the right one, null at the end. Frames
 *                          that are late are dropped without being converted.
 *   nx.videoClose()
 * VP9 decodes with frame threads on the cores the game thread leaves free. */
#include "video.h"
#include "audio_mix.h"
#include "js_canvas.h"
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <switch.h>

extern void fh_log(const char *fmt, ...);

typedef struct {
    AVFormatContext *fmt;
    AVCodecContext *dec;
    struct SwsContext *sws;
    AVFrame *pend, *show;      /* decoded but not yet due / the latest due frame, not yet converted */
    AVPacket *pkt;
    int stream, w, h;
    double tb;
    int has_pend, input_done, done;
    void *surf;
} Video;
static Video *g_v;

static void video_free(void) {
    Video *v = g_v;
    if (!v) return;
    g_v = NULL;
    if (v->sws) sws_freeContext(v->sws);
    av_frame_free(&v->pend);
    av_frame_free(&v->show);
    av_packet_free(&v->pkt);
    avcodec_free_context(&v->dec);
    if (v->fmt) avformat_close_input(&v->fmt);
    if (v->surf) js_canvas_surface_unref(v->surf);
    free(v);
}

/* The whole soundtrack as 48 kHz interleaved stereo float, in a mixer sound. 0 when the file has none / it fails. */
static int load_audio(const char *path, double *dur) {
    AVFormatContext *f = NULL;
    if (avformat_open_input(&f, path, NULL, NULL) < 0) return 0;
    int id = 0;
    const AVCodec *codec = NULL;
    AVCodecContext *c = NULL;
    SwrContext *swr = NULL;
    AVPacket *pkt = av_packet_alloc();
    AVFrame *fr = av_frame_alloc();
    float *pcm = NULL;
    int64_t n = 0, cap = 0;
    if (avformat_find_stream_info(f, NULL) < 0) goto out;
    int as = av_find_best_stream(f, AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0);
    if (as < 0 || !codec) goto out;
    c = avcodec_alloc_context3(codec);
    if (avcodec_parameters_to_context(c, f->streams[as]->codecpar) < 0 || avcodec_open2(c, codec, NULL) < 0) goto out;
    AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;
    if (swr_alloc_set_opts2(&swr, &stereo, AV_SAMPLE_FMT_FLT, AUDIO_RATE, &c->ch_layout, c->sample_fmt, c->sample_rate, 0, NULL) < 0 ||
        swr_init(swr) < 0) goto out;
    for (int flushing = 0;;) {
        if (!flushing) {
            int r = av_read_frame(f, pkt);
            if (r < 0) { avcodec_send_packet(c, NULL); flushing = 1; }
            else { if (pkt->stream_index == as) avcodec_send_packet(c, pkt); av_packet_unref(pkt); }
        }
        int r;
        while ((r = avcodec_receive_frame(c, fr)) == 0) {
            int want = swr_get_out_samples(swr, fr->nb_samples);
            if (n + want > cap) { cap = (n + want) * 2 + 48000; pcm = realloc(pcm, (size_t)cap * 2 * sizeof(float)); }
            uint8_t *dst = (uint8_t *)(pcm + n * 2);
            int got = swr_convert(swr, &dst, want, (const uint8_t **)fr->extended_data, fr->nb_samples);
            if (got > 0) n += got;
            av_frame_unref(fr);
        }
        if (flushing && (r == AVERROR_EOF || r != AVERROR(EAGAIN))) break;
    }
    if (pcm) {                                                   /* what the resampler still holds */
        int want = swr_get_out_samples(swr, 0);
        if (want > 0) {
            if (n + want > cap) { cap = n + want; pcm = realloc(pcm, (size_t)cap * 2 * sizeof(float)); }
            uint8_t *dst = (uint8_t *)(pcm + n * 2);
            int got = swr_convert(swr, &dst, want, NULL, 0);
            if (got > 0) n += got;
        }
    }
    if (n > 0) { *dur = (double)n / AUDIO_RATE; id = audio_mix_add_pcm(pcm, n, AUDIO_RATE); pcm = NULL; }
out:
    free(pcm);
    swr_free(&swr);
    av_frame_free(&fr);
    av_packet_free(&pkt);
    avcodec_free_context(&c);
    avformat_close_input(&f);
    return id;
}

static JSValue vid_open(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    video_free();
    const char *path = argc ? JS_ToCString(ctx, argv[0]) : NULL;
    if (!path) return JS_NULL;
    u64 t0 = armGetSystemTick();
    Video *v = calloc(1, sizeof *v);
    const AVCodec *codec = NULL;
    char url[600];
    snprintf(url, sizeof url, "file:%s", path);        /* FFmpeg would take "sdmc:" for a protocol name */
    if (avformat_open_input(&v->fmt, url, NULL, NULL) < 0 || avformat_find_stream_info(v->fmt, NULL) < 0) goto fail;
    v->stream = av_find_best_stream(v->fmt, AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0);
    if (v->stream < 0 || !codec) goto fail;
    AVStream *st = v->fmt->streams[v->stream];
    v->dec = avcodec_alloc_context3(codec);
    if (avcodec_parameters_to_context(v->dec, st->codecpar) < 0) goto fail;
    v->dec->thread_count = 2;
    v->dec->thread_type = FF_THREAD_FRAME;
    if (avcodec_open2(v->dec, codec, NULL) < 0) goto fail;
    v->w = v->dec->width; v->h = v->dec->height;
    if (v->w <= 0 || v->h <= 0) goto fail;
    v->tb = av_q2d(st->time_base);
    v->pend = av_frame_alloc(); v->show = av_frame_alloc(); v->pkt = av_packet_alloc();
    v->surf = js_canvas_surface_new(v->w, v->h);
    g_v = v;
    double dur = v->fmt->duration > 0 ? v->fmt->duration / (double)AV_TIME_BASE : 0, adur = 0;
    int aid = load_audio(url, &adur);
    fh_log("video: %s %dx%d %s, %.1f s, audio %s (%.1f s), opened in %.0f ms\n", path, v->w, v->h, codec->name, dur,
           aid ? "decoded" : "none", adur, (armGetSystemTick() - t0) * 1000.0 / armGetSystemTickFreq());
    JS_FreeCString(ctx, path);
    JSValue o = JS_NewObject(ctx);
    JS_SetPropertyStr(ctx, o, "width", JS_NewInt32(ctx, v->w));
    JS_SetPropertyStr(ctx, o, "height", JS_NewInt32(ctx, v->h));
    JS_SetPropertyStr(ctx, o, "duration", JS_NewFloat64(ctx, dur));
    JS_SetPropertyStr(ctx, o, "audio", JS_NewInt32(ctx, aid));
    JS_SetPropertyStr(ctx, o, "audioDuration", JS_NewFloat64(ctx, adur));
    return o;
fail:
    fh_log("video: cannot open %s\n", path);
    JS_FreeCString(ctx, path);
    g_v = v;
    video_free();
    return JS_NULL;
}

/* Next decoded frame into v->pend. 0 at the end of the stream. */
static int decode_next(Video *v) {
    for (;;) {
        int r = avcodec_receive_frame(v->dec, v->pend);
        if (r == 0) return 1;
        if (r != AVERROR(EAGAIN) || v->input_done) return 0;
        for (;;) {
            if (av_read_frame(v->fmt, v->pkt) < 0) { avcodec_send_packet(v->dec, NULL); v->input_done = 1; break; }
            int mine = v->pkt->stream_index == v->stream;
            if (mine) avcodec_send_packet(v->dec, v->pkt);
            av_packet_unref(v->pkt);
            if (mine) break;
        }
    }
}

static JSValue vid_frame(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    Video *v = g_v;
    if (!v) return JS_NULL;
    double t = 0;
    if (argc) JS_ToFloat64(ctx, &t, argv[0]);
    int fresh = 0;
    while (!v->done) {
        if (!v->has_pend) {
            if (!decode_next(v)) { v->done = 1; break; }
            v->has_pend = 1;
        }
        int64_t pts = v->pend->best_effort_timestamp;
        if (pts != AV_NOPTS_VALUE && pts * v->tb > t) break;      /* not due yet */
        av_frame_unref(v->show);
        av_frame_move_ref(v->show, v->pend);                      /* due: the newest due frame wins, older ones are dropped */
        v->has_pend = 0;
        fresh = 1;
    }
    if (fresh) {
        AVFrame *f = v->show;
        v->sws = sws_getCachedContext(v->sws, f->width, f->height, f->format, v->w, v->h, AV_PIX_FMT_RGBA, SWS_POINT, NULL, NULL, NULL);
        if (!v->sws) return JS_UNDEFINED;
        uint8_t *dst[4] = {js_canvas_surface_pixels(v->surf)};
        int stride[4] = {v->w * 4};
        sws_scale(v->sws, (const uint8_t *const *)f->data, f->linesize, 0, f->height, dst, stride);
        return js_canvas_surface_wrap(ctx, v->surf);
    }
    return v->done ? JS_NULL : JS_UNDEFINED;
}

static JSValue vid_close(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    video_free();
    return JS_UNDEFINED;
}

void js_video_init(JSContext *ctx, JSValueConst nx) {
    av_log_set_level(AV_LOG_ERROR);
    JS_SetPropertyStr(ctx, nx, "videoOpen", JS_NewCFunction(ctx, vid_open, "videoOpen", 1));
    JS_SetPropertyStr(ctx, nx, "videoFrame", JS_NewCFunction(ctx, vid_frame, "videoFrame", 1));
    JS_SetPropertyStr(ctx, nx, "videoClose", JS_NewCFunction(ctx, vid_close, "videoClose", 0));
}

void video_shutdown(void) { video_free(); }
