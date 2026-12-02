/*:
 * @plugindesc Widescreen: centres the character select (map 10) portraits on a screen wider than 816.
 * @author fh-nx
 *
 * @help
 * The character select shows its portraits, their frames and the highlight as pictures placed for the
 * original 816-pixel screen. The Widescreen Mod widens the background and the description text, so the
 * portraits sat at the left. On map 10 those pictures move right by half the extra width.
 */
(function () {
  var MAP = 10;
  var NAMES = { background_character: 1, border_character: 1, Actor1_1: 1, Actor1_3: 1, Actor1_7: 1, Actor1_8: 1 };
  function shift(name) {
    if (!$gameMap || $gameMap.mapId() !== MAP || !NAMES[name]) return 0;
    return Math.max(0, Math.floor((Graphics.width - 816) / 2));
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
