const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const root = path.resolve(__dirname, '../../..');
const read = file => fs.readFileSync(path.join(root, file), 'utf8');
const feed = read('Telegram/SourceFiles/ayu/features/activity/activity_feed.cpp');
assert.match(feed, /liveUserActivityValue\([\s\S]*?if \(!enabled && !feed->entries\.empty\(\)\) \{\s*feed->entries\.clear\(\);\s*feed->timer\.cancel\(\);\s*feed->changed\.fire/);
assert.match(feed, /session->lifetime\(\)\.add\(\[=\] \{ Feeds\(\)\.erase\(session\);/);
const scroll = read('Telegram/lib_ui/ui/widgets/scroll_area.cpp');
assert.match(scroll, /!AyuUiSettings::isSmoothScroll\(\)[\s\S]*?Qt::NoScrollPhase[\s\S]*?pixelDelta\(\)\.isNull\(\)[\s\S]*?angleDelta\(\) \* AyuUiSettings::getWheelScrollStep\(\)/);
assert.match(scroll, /ev->setAccepted\(scaled\.isAccepted\(\)\)/);
const elastic = read('Telegram/lib_ui/ui/widgets/elastic_scroll.cpp');
assert.match(elastic, /phase == Qt::NoScrollPhase[\s\S]*?!AyuUiSettings::isSmoothScroll\(\) && !touch[\s\S]*?getWheelScrollStep\(\)[\s\S]*?requestBottomContent\(delta\)/);
const method = (source, name) => {
  const start = source.indexOf(`${name}(`);
  assert.notEqual(start, -1, name);
  const end = source.indexOf('\n}', start);
  assert.notEqual(end, -1, name);
  return source.slice(start, end);
};
for (const [source, type, wheel] of [[scroll, 'ScrollArea', 'viewportEvent'], [elastic, 'ElasticScroll', 'handleWheelEvent']]) {
  const body = name => method(source, `${type}::${name}`);
  assert.match(body('cancelSmoothWheel'), /_smoothActive = false;\s*_smoothWheelTimer\.cancel\(\);/);
  assert.match(body('disableScroll'), /if \(dis\) \{\s*cancelSmoothWheel\(\);/);
  assert.match(body('keyPressEvent'), /Key_PageDown[\s\S]*?cancelSmoothWheel\(\);/);
  assert.match(body('keyPressEvent'), /Key_End[\s\S]*?cancelSmoothWheel\(\);/);
  assert.match(body(wheel), /!= Qt::NoScrollPhase[\s\S]*?cancelSmoothWheel\(\);/);
  const tick = body('smoothWheelTick');
  assert.match(tick, /!AyuUiSettings::isSmoothScroll\(\)\) \{\s*cancelSmoothWheel\(\);\s*return;/);
  // The final move can delete the widget: finish before it and return immediately.
  assert.match(tick, /cancelSmoothWheel\(\);\s*[^;]+std::lround\(_smoothTarget\)\)\);\s*return;/);
  assert.match(tick, /base::make_weak\(this\);\s*[^;]+std::lround\(_smoothCurrent\)\)\);\s*if \(!weak \|\| !_smoothActive\) \{\s*return;/);
}
assert.match(method(scroll, 'ScrollArea::setMovingByScrollBar'), /if \(movingByScrollBar\) \{\s*cancelSmoothWheel\(\);/);
assert.match(method(scroll, 'ScrollArea::touchEvent'), /TouchBegin:[\s\S]*?cancelSmoothWheel\(\);/);
assert.match(method(elastic, 'ElasticScroll::ElasticScroll'), /_bar->events\(\)[\s\S]*?MouseButtonPress[\s\S]*?cancelSmoothWheel\(\);/);
const wheel = method(elastic, 'ElasticScroll::handleWheelEvent');
assert.match(wheel, /gsl::finally[\s\S]*?if \(weak\) \{\s*_lastScroll = now;/);
assert.match(wheel, /const auto target = \(_smoothActive \? _smoothTarget : _state.visibleFrom\)\s*\+ delta \* \(AyuUiSettings::getWheelScrollStep\(\) \/ 100\.\);\s*requestBottomContent\(int\(std::lround\(target\)\) - _state.visibleFrom\);\s*if \(weak && !_disabled\) \{\s*startSmoothWheel\(target\);/);
assert.match(method(elastic, 'ElasticScroll::startSmoothWheel'), /_smoothTarget = target;/);
const history = read('Telegram/SourceFiles/history/history_inner_widget.cpp');
assert.match(history, /selectScrollX2\(\)[\s\S]*?OppositeSigns\(_selectBoostSpeed[\s\S]*?std::copysign[\s\S]*?0\.15/);
assert.equal((history.match(/_selectScroll\.cancel\(\);\s*_selectBoostSpeed = 0\.;/g) || []).length, 4);
for (const file of ['history/history_inner_widget.cpp', 'history/view/history_view_list_widget.cpp', 'dialogs/dialogs_inner_widget.cpp']) {
  assert.match(read('Telegram/SourceFiles/' + file), /onlineIndicatorValue\(\s*\)/);
}
assert.match(read('Telegram/SourceFiles/dialogs/dialogs_inner_widget.cpp'), /senderMiniAvatarsValue\(\)[\s\S]*?_rowsScrollCache\.clear\(\)/);
const settings = read('Telegram/SourceFiles/ayu/ayu_settings.cpp');
for (const key of ['smoothCaret', 'smoothScroll']) {
  assert.ok(settings.includes(`s._${key} = j.value("${key}"`), `${key} must load after restart`);
}
const additional = read('Telegram/SourceFiles/ayu/ui/settings/settings_additional.cpp');
const step = method(additional, 'BuildWheelStep');
assert.match(step, /\.steps = \(\(400 - 50\) \/ 10\) \+ 1,/);
assert.match(step, /\.current = settings->wheelScrollStep\(\),/);
assert.match(step, /\.value = settings->wheelScrollStepValue\(\),/);
assert.match(step, /setWheelScrollStep\(val\);/);
assert.match(step, /QString::number\(val\)/);
const mapping = step.match(/\.indexToValue = .*return (\d+) \+ index \* (\d+);/);
assert.ok(mapping);
const stops = Array.from({ length: 36 }, (_, i) => Number(mapping[1]) + i * Number(mapping[2]));
assert.deepEqual([stops[0], stops[5], stops.at(-1)], [50, 100, 400]);
const builder = read('Telegram/SourceFiles/ayu/ui/settings/ayu_builder.cpp');
const sync = method(builder, 'AyuSectionBuilder::addSlider').split('std::move(value) | rpl::on_next').at(-1);
assert.match(sync, /if \(diff < distance\)[\s\S]*?slider->setValue\(index \/ float64\(steps - 1\)\);[\s\S]*?formatLabel\(current\)/);
assert.doesNotMatch(sync, /on(?:Final)?Changed\(/, 'legacy intermediate settings must not be rewritten');
assert.match(additional, /unsigned\(result\.rgb\(\)\)/);
assert.match(additional, /rightJustified\(6, QChar\('0'\)\)/);
assert.match(additional, /ayu_CaretColorAuto\(tr::now\)/);
assert.doesNotMatch(additional, /ayu_CaretColorUseAuto/);
console.log('PASS: live settings source contracts (not runtime GUI tests).');
