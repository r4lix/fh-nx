/*:
 * @plugindesc Widescreen: centres pictures the game placed for the 816-pixel screen (character select, intro characters).
 * @author fh-nx
 *
 * @help
 * The Widescreen Mod widens backgrounds, but some scenes put pictures at positions made for the original 816-pixel
 * screen, so they sat at the left of the wider one:
 *  - character select (map 10): portraits, their frames and the highlight;
 *  - intro and ending scenes (maps 73 and 86): the characters (intro_* pictures). The widened background and the fog
 *    already span the screen and stay where they are.
 * Those pictures move right by half the extra width.
 */
(function () {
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
  // Choices (Yes / No, game mode...): MV and YEP_MessageCore put them against the message box (right below a box at the
  // top, right above one at the bottom), off to one side of the tall 1280x720 screen. They go to the middle of the screen,
  // still clear of the message box.
  var place = Window_ChoiceList.prototype.updatePlacement;
  Window_ChoiceList.prototype.updatePlacement = function () {
    place.call(this);
    var mw = this._messageWindow;
    if (!mw) return;
    var mid = Math.floor((Graphics.boxHeight - this.height) / 2), pos = $gameMessage.positionType();
    if (pos === 0) this.y = Math.max(mw.height, mid);
    else if (pos === 2) this.y = Math.min(Graphics.boxHeight - mw.height - this.height, mid);
  };
  var move = Game_Picture.prototype.move;
  Game_Picture.prototype.move = function (origin, x, y, scaleX, scaleY, opacity, blendMode, duration) {
    move.call(this, origin, x + shift(this._name), y, scaleX, scaleY, opacity, blendMode, duration);
  };
})();
