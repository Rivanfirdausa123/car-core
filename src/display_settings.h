#pragma once

#include <QObject>
#include <QSettings>

// Light or dark screen, switched with the button in the status bar.
// Kept between runs.
class DisplaySettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool light READ light WRITE setLight NOTIFY lightChanged)

public:
    explicit DisplaySettings(QObject* parent = nullptr);

    bool light() const { return light_; }
    void setLight(bool light);
    Q_INVOKABLE void toggle() { setLight(!light_); }

    // From the command line: for this run only, not saved
    void force(bool light);

Q_SIGNALS:
    void lightChanged();

private:
    QSettings settings_{QStringLiteral("car-core"), QStringLiteral("car-core")};  // ~/.config/car-core/
    bool light_ = false;
    bool forced_ = false;
};
