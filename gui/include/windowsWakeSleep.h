#pragma once

#include <QObject>
#include <windows.h>

typedef enum windows_wake_state_t {
    Awake = 0,
    AboutToSleep = 1,
    Sleeping = 2
} WindowsWakeState;

class WindowsWakeSleep : public QObject
{
	Q_OBJECT

public:
    WindowsWakeSleep(QObject *parent = nullptr);
    ~WindowsWakeSleep();
    void awake();
    void aboutToSleep();
    WindowsWakeState getWakeState();
    void setWakeState(WindowsWakeState state);

signals:
    void wokeUp();
    void sleeping();

private:
    // 与 DEVICE_NOTIFY_SUBSCRIBE_PARAMETERS 布局一致；按实例保存，注册期间必须保持存活
    struct PowerNotifySubscribeParams {
        ULONG (CALLBACK *callback)(PVOID context, ULONG type, PVOID setting);
        PVOID context;
    };
    PowerNotifySubscribeParams power_notify_params = {};
    HPOWERNOTIFY hPowerNotify = {};
    WindowsWakeState wake_state = WindowsWakeState::Awake;
};