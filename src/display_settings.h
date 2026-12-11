#pragma once

#include <QObject>
#include <QSettings>

// Day / night choice for the screen. Kept between runs.
class DisplaySettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int mode READ mode WRITE setMode NOTIFY modeChanged)

public:
    enum Mode { Auto = 0, Day = 1, Night = 2 };
    Q_ENUM(Mode)

    explicit DisplaySettings(QObject* parent = nullptr);

    int mode() const { return mode_; }
    void setMode(int mode);

    // From the command line: overrides the saved value for this run only
    void force(int mode);

Q_SIGNALS:
    void modeChanged();

private:
    QSettings settings_{QStringLiteral("car-core"), QStringLiteral("car-core")};  // ~/.config/car-core/
    int mode_ = Auto;
    bool forced_ = false;
};
