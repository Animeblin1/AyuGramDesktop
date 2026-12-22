// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/features/activity/activity_feed.h"

#include "ayu/ayu_settings.h"
#include "base/flat_map.h"
#include "base/timer.h"
#include "data/data_peer.h"
#include "data/data_user.h"
#include "main/main_session.h"

namespace Ayu::ActivityFeed {
namespace {

struct Entry {
	Activity activity;
	crl::time until = 0;
};

struct Feed {
	rpl::event_stream<PeerId> changed;
	base::flat_map<std::tuple<PeerId, PeerId, MsgId>, Entry> entries;
	base::Timer timer{ [=] {
		const auto now = crl::now();
		auto expired = false;
		for (auto i = entries.begin(); i != entries.end();) {
			if (i->second.until <= now) {
				i = entries.erase(i);
				expired = true;
			} else {
				++i;
			}
		}
		if (entries.empty()) {
			timer.cancel();
		}
		if (expired) {
			changed.fire({});
		}
	} };
};

auto &Feeds() {
	static base::flat_map<Main::Session*, Feed*> feeds;
	return feeds;
}

Feed *FindFeed(not_null<UserData*> user) {
	const auto &feeds = Feeds();
	const auto i = feeds.find(&user->session());
	return (i != feeds.end()) ? i->second : nullptr;
}

Feed &SessionFeed(Main::Session *session) {
	auto &feeds = Feeds();
	auto &feed = feeds[session];
	if (!feed) {
		feed = session->lifetime().make_state<Feed>();
		AyuSettings::getInstance().liveUserActivityValue(
		) | rpl::skip(1) | rpl::on_next([=](bool enabled) {
			if (!enabled && !feed->entries.empty()) {
				feed->entries.clear();
				feed->timer.cancel();
				feed->changed.fire({});
			}
		}, session->lifetime());
		session->lifetime().add([=] { Feeds().erase(session); });
	}
	return *feed;
}

} // namespace

void HandleSendAction(
		not_null<UserData*> from,
		not_null<PeerData*> where,
		const QString &actionText,
		const QString &topicName,
		bool typing,
		TimeId when,
		MsgId topic,
		bool cancel) {
	if (!AyuSettings::getInstance().liveUserActivity() || !when) {
		return;
	}
	if (cancel) {
		ClearActivity(from, where, topic);
		return;
	} else if (actionText.isEmpty()) {
		return;
	}
	auto &feed = SessionFeed(&from->session());
	auto &entry = feed.entries[{ from->id, where->id, topic }];
	entry.activity.text = where->isUser()
		? actionText
		: u"%1 в «%2»"_q.arg(actionText, where->name());
	if (!where->isUser() && !topicName.isEmpty()) {
		entry.activity.text += u" в «%1»"_q.arg(topicName);
	}
	entry.activity.typing = typing;
	entry.until = crl::now() + 7000;
	if (!feed.timer.isActive()) {
		feed.timer.callEach(1000);
	}
	feed.changed.fire_copy(from->id);
}

std::optional<Activity> CurrentActivity(not_null<UserData*> user) {
	if (!AyuSettings::getInstance().liveUserActivity()) {
		return std::nullopt;
	}
	const auto feed = FindFeed(user);
	if (!feed) {
		return std::nullopt;
	}
	const auto &entries = feed->entries;
	const auto now = crl::now();
	const Entry *latest = nullptr;
	for (const auto &[key, entry] : entries) {
		if (std::get<0>(key) == user->id
			&& now < entry.until
			&& (!latest || entry.until > latest->until)) {
			latest = &entry;
		}
	}
	return latest ? std::make_optional(latest->activity) : std::nullopt;
}

void ClearActivity(
		not_null<UserData*> from,
		not_null<PeerData*> where,
		MsgId topic) {
	const auto feed = FindFeed(from);
	const auto key = std::tuple{ from->id, where->id, topic };
	if (feed && feed->entries.erase(key)) {
		if (feed->entries.empty()) {
			feed->timer.cancel();
		}
		feed->changed.fire_copy(from->id);
	}
}

rpl::producer<PeerId> ActivityChanged(Main::Session &session) {
	return SessionFeed(&session).changed.events();
}

} // namespace Ayu::ActivityFeed
