/*:
 * @plugindesc Widescreen: centres pictures the game placed for the 816-pixel screen (character select, intro characters)
 * and puts ambiance lines where they are in 4:3.
 * @author fh-nx
 *
 * @help
 * The Widescreen Mod widens backgrounds, but some scenes put pictures at positions made for the original 816-pixel
 * screen, so they sat at the left of the wider one:
 *  - character select (map 10): portraits, their frames and the highlight;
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
  var SELECT = { background_character: 1, border_character: 1, Actor1_1: 1, Actor1_3: 1, Actor1_7: 1, Actor1_8: 1 };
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
  var move = Game_Picture.prototype.move;
  Game_Picture.prototype.move = function (origin, x, y, scaleX, scaleY, opacity, blendMode, duration) {
    move.call(this, origin, x + shift(this._name), y, scaleX, scaleY, opacity, blendMode, duration);
  };
})();
