// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#pragma once

#include "base/basic_types.h"

namespace Ui {
class RpWidget;
} // namespace Ui

namespace AyuInfra {

void init();
[[nodiscard]] bool memoryPressure();
void onWindowHidden(not_null<Ui::RpWidget*> widget, Fn<void()> trim);

}
