#include "SoundPlayer.h"

#include <QApplication>
#include <QByteArray>
#include <QFile>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

namespace momentum::sound {

void playPomodoroComplete() {
    // Keep automated offscreen test runs completely silent
    if (QCoreApplication::instance() &&
        QGuiApplication::platformName() == QLatin1String("offscreen")) {
        return;
    }

#ifdef Q_OS_WIN
    static QByteArray wavData;
    if (wavData.isEmpty()) {
        QFile f(QStringLiteral(":/sounds/pomodoro_complete.wav"));
        if (f.open(QIODevice::ReadOnly)) {
            wavData = f.readAll();
        }
    }
    if (!wavData.isEmpty()) {
        PlaySoundW(reinterpret_cast<LPCWSTR>(wavData.constData()),
                   nullptr,
                   SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    } else {
        MessageBeep(MB_OK);
    }
#else
    QApplication::beep();
#endif
}

} // namespace momentum::sound
