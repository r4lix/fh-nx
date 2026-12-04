/*:
 * @plugindesc Widescreen: centres pictures the game placed for the 816-pixel screen (character select, intro characters)
 * and puts ambiance lines where they are in 4:3.
 * @author fh-nx
 *
 * @help
 * The Widescreen Mod widens backgrounds, but some scenes put pictures at positions made for the original 816-pixel
 * screen, so they sat at the left of the wider one:
 *  - character select (map 10): portraits, their frames and the highlight, and the arrows and fifth portrait (Actor1_4)
 *    that Harbingers of the Cruel Age adds. A description picture (text_*) moves only if it is not one the Widescreen Mod
 *    widened (the mod's own are 938 pixels wide, a mod's new one such as text_girl is 720);
 *  - intro and ending scenes (maps 73 and 86): the characters (intro_* pictures). The widened background and the fog
 *    already span the screen and stay where they are.
 * Those pictures move right by half the extra width.
 *
 * Ambiance lines (YEP_GabWindow) sit at the bottom of the 720-pixel screen on maps and right above the command window
 * in battle, as they do in 4:3.
 */
(function () {
  if (typeof Yanfly !== "undefined" && Yanfly.Param && Yanfly.Param.GabMapYLoc !== undefined) {
    Yanfly.Param.GabMapYLoc = 656;
    Yanfly.Param.GabBattleYLoc = 469;
  }
  var SELECT = { background_character: 1, border_character: 1, Actor1_1: 1, Actor1_3: 1, Actor1_4: 1, Actor1_7: 1, Actor1_8: 1,
                 arrow_left: 1, arrow_right: 1 };
  var WIDE = { intro_background: 1, intro_fog: 1 };
  function centred(name) {
    if (!$gameMap || !name) return false;
    var map = $gameMap.mapId();
    if (map === 10) return !!SELECT[name];
    if (map === 73 || map === 86) return name.indexOf("intro_") === 0 && !WIDE[name];
    return false;
  }
  function shift(name) {
    return centred(name) ? Math.max(0, Math.floor((Graphics.width - 816) / 2)) : 0;
  }
  var show = Game_Picture.prototype.show;
  Game_Picture.prototype.show = function (name, origin, x, y, scaleX, scaleY, opacity, blendMode) {
    show.call(this, name, origin, x + shift(name), y, scaleX, scaleY, opacity, blendMode);
  };
  var update = Sprite_Picture.prototype.updatePosition;
  Sprite_Picture.prototype.updatePosition = function () {
    update.call(this);
    var p = this.picture(), b = this.bitmap;
    if (p && $gameMap && $gameMap.mapId() === 10 && p.name().indexOf("text_") === 0 && b && b.width > 0 && b.width <= 816)
      this.x += Math.max(0, Math.floor((Graphics.width - 816) / 2) - 12);   // where the mod's own boxes sit (x 270 at 1280)
  };
  var move = Game_Picture.prototype.move;
  Game_Picture.prototype.move = function (origin, x, y, scaleX, scaleY, opacity, blendMode, duration) {
    move.call(this, origin, x + shift(this._name), y, scaleX, scaleY, opacity, blendMode, duration);
  };
})();
