#include "display_settings.h"

namespace {
const QString kModeKey = QStringLiteral("display/mode");
}

DisplaySettings::DisplaySettings(QObject* parent)
    : QObject(parent)
{
    const int saved = settings_.value(kModeKey, Auto).toInt();
    mode_ = (saved >= Auto && saved <= Night) ? saved : Auto;
}

void DisplaySettings::setMode(int mode)
{
    if (mode < Auto || mode > Night || mode == mode_) {
        return;
    }
    mode_ = mode;
    if (!forced_) {
        settings_.setValue(kModeKey, mode_);
    }
    Q_EMIT modeChanged();
}

void DisplaySettings::force(int mode)
{
    forced_ = true;
    setMode(mode);
}
