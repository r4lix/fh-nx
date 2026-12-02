#pragma once
#include "quickjs.h"

void js_video_init(JSContext *ctx, JSValueConst nx);   /* nx.videoOpen / videoFrame / videoClose (FFmpeg, WebM) */
void video_shutdown(void);
