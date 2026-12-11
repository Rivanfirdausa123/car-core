#include "display_settings.h"

namespace {
const QString kLightKey = QStringLiteral("display/light");
}

DisplaySettings::DisplaySettings(QObject* parent)
    : QObject(parent)
    , light_(settings_.value(kLightKey, false).toBool())
{
}

void DisplaySettings::setLight(bool light)
{
    if (light == light_) {
        return;
    }
    light_ = light;
    if (!forced_) {
        settings_.setValue(kLightKey, light_);
    }
    Q_EMIT lightChanged();
}

void DisplaySettings::force(bool light)
{
    forced_ = true;
    setLight(light);
}
