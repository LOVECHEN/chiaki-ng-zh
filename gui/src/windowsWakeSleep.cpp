#include "windowsWakeSleep.h"
#include "qmlmainwindow.h"
extern "C" {
#include <powrprof.h>
}
#pragma comment(lib, "powrprof.lib")

#ifndef DEVICE_NOTIFY_CALLBACK
#define DEVICE_NOTIFY_CALLBACK 2
#endif

static ULONG CALLBACK MySleepCallBack(PVOID windowsWakeSleep, ULONG messageType, PVOID Setting)
{
    Q_UNUSED(Setting);
    WindowsWakeSleep *windows_wake_sleep = reinterpret_cast<WindowsWakeSleep *>(windowsWakeSleep);
    if (!windows_wake_sleep)
        return 0;
    switch (messageType)
    {
        case PBT_APMSUSPEND:
            /* System is suspending
                Perform needed actions before system goes to sleep
            */
            windows_wake_sleep->aboutToSleep();
            break;

        case PBT_APMRESUMESUSPEND:

            /* System is resuming from suspend
                Perform needed action after waking up
            */
            windows_wake_sleep->awake();
            break;

        case PBT_APMRESUMEAUTOMATIC:

            /* System is resuming automatically (i.e., scheduled wake-up)
                Perform needed action after waking up
            */
            windows_wake_sleep->awake();
            break; 

        default:

            break;
    }
    return 0;
}

WindowsWakeSleep::WindowsWakeSleep(QObject *parent)
    : QObject(parent)
    , wake_state(WindowsWakeState::Awake)
{
    // 每个实例各自持有订阅参数：注册期间该结构体必须保持存活，且 Context 必须指向当前实例
    // （旧实现用 static，只在首次构造时初始化，重建对象后回调拿到的是已释放的旧 this）。
    power_notify_params.callback = MySleepCallBack;
    power_notify_params.context = this;
    // register to receive system sleep notifications
    hPowerNotify = RegisterSuspendResumeNotification(&power_notify_params, DEVICE_NOTIFY_CALLBACK);
    if (hPowerNotify == NULL)
    {
        qCCritical(chiakiGui) << "Failed to register for system sleep notifications with error:" << GetLastError();
    }
}

WindowsWakeSleep::~WindowsWakeSleep()
{
    // unregister for system sleep notifications
    if (hPowerNotify)
    {
        UnregisterSuspendResumeNotification(hPowerNotify);
        hPowerNotify = NULL;
    }
}

void WindowsWakeSleep::setWakeState(WindowsWakeState state)
{
    this->wake_state = state;
}

WindowsWakeState WindowsWakeSleep::getWakeState()
{
    return this->wake_state;
}

void WindowsWakeSleep::awake()
{
    emit wokeUp();
}

void WindowsWakeSleep::aboutToSleep()
{
    setWakeState(WindowsWakeState::AboutToSleep);
    emit sleeping();
}
