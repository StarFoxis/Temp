#include "DeviceManager.h"
#include <QDebug>
#include <QRegularExpression>

#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "cfgmgr32.lib")

// ============================================================================
// Получить GUID класса по имени (например, "Многофункциональные устройства")
// ============================================================================
GUID DeviceManager::getGuidByClassName(const QString &className)
{
    GUID guid = GUID_NULL;
    
    // Конвертируем QString в wchar_t
    std::wstring wideName = className.toStdWString();
    
    // Буфер для GUID (может быть несколько, но мы берём первый)
    GUID guids[10];
    DWORD requiredSize = 0;
    
    // Получаем GUID по имени класса
    BOOL result = SetupDiClassGuidsFromNameW(
        wideName.c_str(),
        guids,
        sizeof(guids) / sizeof(GUID),
        &requiredSize
    );
    
    if (result && requiredSize > 0) {
        guid = guids[0];
    } else {
        qWarning() << "Не удалось найти GUID для класса:" << className;
        qWarning() << "Код ошибки:" << GetLastError();
    }
    
    return guid;
}

// ============================================================================
// Получить имя класса по GUID
// ============================================================================
QString DeviceManager::getClassNameByGuid(const GUID &classGuid)
{
    WCHAR className[256] = {0};
    
    BOOL result = SetupDiClassNameFromGuidW(
        &classGuid,
        className,
        sizeof(className) / sizeof(WCHAR),
        nullptr
    );
    
    if (result) {
        return QString::fromWCharArray(className);
    }
    
    return QString();
}

// ============================================================================
// Внутренний метод: перезапустить конкретное устройство
// ============================================================================
bool DeviceManager::restartDevice(HDEVINFO deviceInfoSet, PSP_DEVINFO_DATA deviceInfoData)
{
    // Структура для изменения свойств устройства
    SP_PROPCHANGE_PARAMS params;
    ZeroMemory(&params, sizeof(params));
    params.ClassInstallHeader.cbSize = sizeof(SP_CLASSINSTALL_HEADER);
    params.ClassInstallHeader.InstallFunction = DIF_PROPERTYCHANGE;
    params.StateChange = DICS_DISABLE;  // Сначала отключаем
    params.Scope = DICS_FLAG_GLOBAL;
    params.HwProfile = 0;
    
    // Устанавливаем параметры
    if (!SetupDiSetClassInstallParamsW(
            deviceInfoSet, 
            deviceInfoData, 
            &params.ClassInstallHeader, 
            sizeof(params))) 
    {
        qWarning() << "SetupDiSetClassInstallParams (DISABLE) failed:" << GetLastError();
        return false;
    }
    
    // Вызываем установщик для отключения
    if (!SetupDiCallClassInstaller(
            DIF_PROPERTYCHANGE, 
            deviceInfoSet, 
            deviceInfoData)) 
    {
        qWarning() << "SetupDiCallClassInstaller (DISABLE) failed:" << GetLastError();
        return false;
    }
    
    // Ждём немного перед включением
    Sleep(500);
    
    // Теперь включаем устройство обратно
    params.StateChange = DICS_ENABLE;
    
    if (!SetupDiSetClassInstallParamsW(
            deviceInfoSet, 
            deviceInfoData, 
            &params.ClassInstallHeader, 
            sizeof(params))) 
    {
        qWarning() << "SetupDiSetClassInstallParams (ENABLE) failed:" << GetLastError();
        return false;
    }
    
    if (!SetupDiCallClassInstaller(
            DIF_PROPERTYCHANGE, 
            deviceInfoSet, 
            deviceInfoData)) 
    {
        qWarning() << "SetupDiCallClassInstaller (ENABLE) failed:" << GetLastError();
        return false;
    }
    
    return true;
}

// ============================================================================
// Перезапустить устройство по Instance ID
// ============================================================================
bool DeviceManager::restartDeviceByInstanceId(const QString &instanceId)
{
    if (instanceId.isEmpty()) {
        qWarning() << "Instance ID не может быть пустым";
        return false;
    }
    
    // Получаем список всех устройств
    HDEVINFO deviceInfoSet = SetupDiGetClassDevsW(
        nullptr,
        nullptr,
        nullptr,
        DIGCF_PRESENT | DIGCF_ALLCLASSES
    );
    
    if (deviceInfoSet == INVALID_HANDLE_VALUE) {
        qWarning() << "SetupDiGetClassDevs failed:" << GetLastError();
        return false;
    }
    
    SP_DEVINFO_DATA deviceInfoData;
    ZeroMemory(&deviceInfoData, sizeof(SP_DEVINFO_DATA));
    deviceInfoData.cbSize = sizeof(SP_DEVINFO_DATA);
    
    bool found = false;
    bool restarted = false;
    
    // Перебираем все устройства
    for (DWORD i = 0; 
         SetupDiEnumDeviceInfo(deviceInfoSet, i, &deviceInfoData); 
         ++i) 
    {
        // Получаем Instance ID устройства
        DWORD requiredSize = 0;
        SetupDiGetDeviceRegistryPropertyW(
            deviceInfoSet, &deviceInfoData, SPDRP_INSTANCE_ID,
            nullptr, nullptr, 0, &requiredSize);
        
        if (requiredSize == 0) continue;
        
        QByteArray buffer(requiredSize, '\0');
        if (!SetupDiGetDeviceRegistryPropertyW(
                deviceInfoSet, &deviceInfoData, SPDRP_INSTANCE_ID,
                nullptr, reinterpret_cast<PBYTE>(buffer.data()), 
                requiredSize, nullptr)) 
        {
            continue;
        }
        
        QString currentInstanceId = QString::fromWCharArray(
            reinterpret_cast<const wchar_t*>(buffer.data()));
        
        // Сравниваем с искомым (регистронезависимо)
        if (currentInstanceId.compare(instanceId, Qt::CaseInsensitive) == 0) {
            found = true;
            
            // Получаем описание устройства для логирования
            SetupDiGetDeviceRegistryPropertyW(
                deviceInfoSet, &deviceInfoData, SPDRP_DEVICEDESC,
                nullptr, nullptr, 0, &requiredSize);
            
            QString deviceName = "Неизвестное устройство";
            if (requiredSize > 0) {
                buffer.resize(requiredSize);
                if (SetupDiGetDeviceRegistryPropertyW(
                        deviceInfoSet, &deviceInfoData, SPDRP_DEVICEDESC,
                        nullptr, reinterpret_cast<PBYTE>(buffer.data()), 
                        requiredSize, nullptr)) 
                {
                    deviceName = QString::fromWCharArray(
                        reinterpret_cast<const wchar_t*>(buffer.data()));
                }
            }
            
            qDebug() << "Найдено устройство:" << deviceName;
            qDebug() << "Instance ID:" << currentInstanceId;
            
            // Перезапускаем устройство
            restarted = restartDevice(deviceInfoSet, &deviceInfoData);
            
            if (restarted) {
                qDebug() << "Устройство успешно перезапущено";
            } else {
                qWarning() << "Не удалось перезапустить устройство";
            }
            
            break;
        }
    }
    
    SetupDiDestroyDeviceInfoList(deviceInfoSet);
    
    if (!found) {
        qWarning() << "Устройство с Instance ID не найдено:" << instanceId;
    }
    
    return restarted;
}

// ============================================================================
// Перезапустить устройство по Hardware ID
// ============================================================================
bool DeviceManager::restartDeviceByHardwareId(const QString &hardwareId)
{
    if (hardwareId.isEmpty()) {
        qWarning() << "Hardware ID не может быть пустым";
        return false;
    }
    
    // Находим все устройства с таким Hardware ID
    QStringList instanceIds = findDevicesByHardwareId(hardwareId);
    
    if (instanceIds.isEmpty()) {
        qWarning() << "Устройства с Hardware ID не найдены:" << hardwareId;
        return false;
    }
    
    bool allSuccess = true;
    
    // Перезапускаем каждое найденное устройство
    for (const QString &instanceId : instanceIds) {
        qDebug() << "Перезапуск устройства:" << instanceId;
        if (!restartDeviceByInstanceId(instanceId)) {
            allSuccess = false;
        }
    }
    
    return allSuccess;
}

// ============================================================================
// Перезапустить все устройства указанного класса
// ============================================================================
bool DeviceManager::restartDevicesByClassGuid(const GUID &classGuid)
{
    if (IsEqualGUID(classGuid, GUID_NULL)) {
        qWarning() << "Невалидный GUID класса";
        return false;
    }
    
    // Находим все устройства этого класса
    QStringList instanceIds = findDevicesByClassGuid(classGuid);
    
    if (instanceIds.isEmpty()) {
        qWarning() << "Устройства класса не найдены";
        return false;
    }
    
    QString className = getClassNameByGuid(classGuid);
    qDebug() << "Найдено устройств класса" << className << ":" << instanceIds.size();
    
    bool allSuccess = true;
    
    // Перезапускаем каждое устройство
    for (const QString &instanceId : instanceIds) {
        qDebug() << "Перезапуск:" << instanceId;
        if (!restartDeviceByInstanceId(instanceId)) {
            allSuccess = false;
        }
    }
    
    return allSuccess;
}

// ============================================================================
// Найти устройства по Hardware ID
// ============================================================================
QStringList DeviceManager::findDevicesByHardwareId(const QString &hardwareId)
{
    QStringList result;
    
    HDEVINFO deviceInfoSet = SetupDiGetClassDevsW(
        nullptr, nullptr, nullptr,
        DIGCF_PRESENT | DIGCF_ALLCLASSES);
    
    if (deviceInfoSet == INVALID_HANDLE_VALUE) {
        return result;
    }
    
    SP_DEVINFO_DATA deviceInfoData;
    ZeroMemory(&deviceInfoData, sizeof(SP_DEVINFO_DATA));
    deviceInfoData.cbSize = sizeof(SP_DEVINFO_DATA);
    
    for (DWORD i = 0; 
         SetupDiEnumDeviceInfo(deviceInfoSet, i, &deviceInfoData); 
         ++i) 
    {
        // Получаем Hardware ID (может быть несколько)
        DWORD requiredSize = 0;
        SetupDiGetDeviceRegistryPropertyW(
            deviceInfoSet, &deviceInfoData, SPDRP_HARDWAREID,
            nullptr, nullptr, 0, &requiredSize);
        
        if (requiredSize == 0) continue;
        
        QByteArray buffer(requiredSize, '\0');
        if (!SetupDiGetDeviceRegistryPropertyW(
                deviceInfoSet, &deviceInfoData, SPDRP_HARDWAREID,
                nullptr, reinterpret_cast<PBYTE>(buffer.data()), 
                requiredSize, nullptr)) 
        {
            continue;
        }
        
        // Парсим MULTI_SZ
        const wchar_t* ptr = reinterpret_cast<const wchar_t*>(buffer.data());
        bool match = false;
        
        while (*ptr != L'\0') {
            QString currentHwId = QString::fromWCharArray(ptr);
            if (currentHwId.contains(hardwareId, Qt::CaseInsensitive)) {
                match = true;
                break;
            }
            ptr += wcslen(ptr) + 1;
        }
        
        if (match) {
            // Получаем Instance ID
            SetupDiGetDeviceRegistryPropertyW(
                deviceInfoSet, &deviceInfoData, SPDRP_INSTANCE_ID,
                nullptr, nullptr, 0, &requiredSize);
            
            if (requiredSize > 0) {
                buffer.resize(requiredSize);
                if (SetupDiGetDeviceRegistryPropertyW(
                        deviceInfoSet, &deviceInfoData, SPDRP_INSTANCE_ID,
                        nullptr, reinterpret_cast<PBYTE>(buffer.data()), 
                        requiredSize, nullptr)) 
                {
                    QString instanceId = QString::fromWCharArray(
                        reinterpret_cast<const wchar_t*>(buffer.data()));
                    result.append(instanceId);
                }
            }
        }
    }
    
    SetupDiDestroyDeviceInfoList(deviceInfoSet);
    return result;
}

// ============================================================================
// Найти устройства по GUID класса
// ============================================================================
QStringList DeviceManager::findDevicesByClassGuid(const GUID &classGuid)
{
    QStringList result;
    
    HDEVINFO deviceInfoSet = SetupDiGetClassDevsW(
        &classGuid, nullptr, nullptr, DIGCF_PRESENT);
    
    if (deviceInfoSet == INVALID_HANDLE_VALUE) {
        return result;
    }
    
    SP_DEVINFO_DATA deviceInfoData;
    ZeroMemory(&deviceInfoData, sizeof(SP_DEVINFO_DATA));
    deviceInfoData.cbSize = sizeof(SP_DEVINFO_DATA);
    
    for (DWORD i = 0; 
         SetupDiEnumDeviceInfo(deviceInfoSet, i, &deviceInfoData); 
         ++i) 
    {
        DWORD requiredSize = 0;
        SetupDiGetDeviceRegistryPropertyW(
            deviceInfoSet, &deviceInfoData, SPDRP_INSTANCE_ID,
            nullptr, nullptr, 0, &requiredSize);
        
        if (requiredSize > 0) {
            QByteArray buffer(requiredSize, '\0');
            if (SetupDiGetDeviceRegistryPropertyW(
                    deviceInfoSet, &deviceInfoData, SPDRP_INSTANCE_ID,
                    nullptr, reinterpret_cast<PBYTE>(buffer.data()), 
                    requiredSize, nullptr)) 
            {
                QString instanceId = QString::fromWCharArray(
                    reinterpret_cast<const wchar_t*>(buffer.data()));
                result.append(instanceId);
            }
        }
    }
    
    SetupDiDestroyDeviceInfoList(deviceInfoSet);
    return result;
}
