#pragma once

#include <QString>
#include <QList>
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>

class DeviceManager {
public:
    // Получить GUID класса устройства по его имени (например, "Многофункциональные устройства")
    static GUID getGuidByClassName(const QString &className);
    
    // Перезапустить устройство по Instance ID (например, "PCI\VEN_...")
    static bool restartDeviceByInstanceId(const QString &instanceId);
    
    // Перезапустить устройство по Hardware ID (например, "PCI\VEN_10B5&DEV_9050")
    static bool restartDeviceByHardwareId(const QString &hardwareId);
    
    // Перезапустить все устройства указанного класса
    static bool restartDevicesByClassGuid(const GUID &classGuid);
    
    // Получить список Instance ID устройств по Hardware ID
    static QStringList findDevicesByHardwareId(const QString &hardwareId);
    
    // Получить список Instance ID устройств по классу
    static QStringList findDevicesByClassGuid(const GUID &classGuid);

private:
    // Внутренний метод для перезапуска конкретного устройства
    static bool restartDevice(HDEVINFO deviceInfoSet, PSP_DEVINFO_DATA deviceInfoData);
    
    // Получить имя класса по GUID
    static QString getClassNameByGuid(const GUID &classGuid);
};
