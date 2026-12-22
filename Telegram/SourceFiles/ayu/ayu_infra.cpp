// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/ayu_infra.h"

#include "ayu/ayu_lang.h"
#include "ayu/ayu_settings.h"
#include "ayu/ayu_ui_settings.h"
#include "ayu/ayu_worker.h"
#include "ayu/data/ayu_database.h"
#include "ayu/ui/ayu_logo.h"
#include "features/translator/ayu_translator.h"
#include "base/event_filter.h"
#include "base/invoke_queued.h"
#include "base/timer.h"
#include "lang/lang_instance.h"
#include "ui/rp_widget.h"
#include "ui/chat/chat_style_radius.h"
#include "utils/rc_manager.h"

#ifdef Q_OS_WIN
#include "ayu/utils/windows_utils.h"
#endif

namespace AyuInfra {

bool memoryPressure() {
#ifdef Q_OS_WIN
	return WindowsMemoryPressure();
#else
	return false;
#endif
}

void onWindowHidden(not_null<Ui::RpWidget*> widget, Fn<void()> trim) {
	// Let the scroll area finish parenting the list before watching its window.
	InvokeQueued(widget, [=] {
		struct State {
			base::Timer timer;
			bool trimmed = false;
		};
		const auto state = widget->lifetime().make_state<State>();
		const auto hidden = [=] {
			const auto top = widget->window();
			return top->isHidden() || top->isMinimized();
		};
		state->timer.setCallback([=] {
			if (hidden() && !state->trimmed) {
				state->trimmed = true;
				trim();
			}
		});
		const auto sync = [=] {
			if (!hidden()) {
				state->timer.cancel();
				if (std::exchange(state->trimmed, false)) {
					widget->update();
				}
			} else if (!state->trimmed && !state->timer.isActive()) {
				state->timer.callOnce(memoryPressure() ? 15000 : 90000);
			}
		};
		base::install_event_filter(widget->window(), [=](not_null<QEvent*> e) {
			if (e->type() == QEvent::Hide || e->type() == QEvent::Show
					|| e->type() == QEvent::WindowStateChange) {
				InvokeQueued(widget, sync);
			}
			return base::EventFilterResult::Continue;
		}, widget->lifetime());
		sync();
	});
}

void initLang() {
	AyuLanguage::init();
}

void initUiSettings() {
	const auto &settings = AyuSettings::getInstance();

	AyuUiSettings::setMonoFont(settings.monoFont());
	AyuUiSettings::setWideMultiplier(settings.wideMultiplier());
	AyuUiSettings::setMaterialSwitches(settings.materialSwitches());
	AyuUiSettings::setSmoothCaret(settings.smoothCaret());
	AyuUiSettings::setSmoothScroll(settings.smoothScroll());
	AyuUiSettings::setAvatarCorners(settings.avatarCorners());
	AyuUiSettings::setCaretSpeed(settings.caretSpeed());
	AyuUiSettings::setCaretBlink(settings.caretBlink());
	AyuUiSettings::setBlinkMs(settings.blinkMs());
	AyuUiSettings::setCaretAccent(settings.caretAccent());
	AyuUiSettings::setCaretCustomColor(settings.caretCustomColor());
	AyuUiSettings::setScrollSmoothSpeed(settings.scrollSpeed());
	AyuUiSettings::setWheelScrollStep(settings.wheelScrollStep());
	Ui::SetAppliedBubbleRadius(settings.messageBubbleRadius());
}

void initDatabase() {
	AyuDatabase::initialize();
}

void initWorker() {
	AyuWorker::initialize();
}

void initRCManager() {
	RCManager::getInstance().start();
}

void initTranslator() {
	Ayu::Translator::TranslateManager::init();
}

void initIcon() {
#ifdef Q_OS_WIN
	AyuAssets::loadAppIco();
	reloadAppIconFromTaskBar();
#endif
}

void init() {
	initLang();
	initDatabase();
	initUiSettings();
	initIcon();
	initWorker();
	initRCManager();
	initTranslator();
}

}
