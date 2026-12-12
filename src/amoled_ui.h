#pragma once

#include <stdint.h>

namespace AmoledUI {

  /// Inicializuje stav UI a vykreslí úvodní obrazovku. Volat po hwInit() a Settings::begin().
  void begin();

  /// Obsluhuje dotyk, tlačítka, auto-zhasnutí displeje a překreslování (volat v loop()).
  void loop();

  /// Okamžitě rozsvítí displej a resetuje časovač zhasnutí.
  void wake();

  /// Vynutí překreslení při dalším průchodu smyčkou.
  void invalidate();

}  // namespace AmoledUI
