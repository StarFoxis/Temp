# Для работы скрипта установите: pip install reportlab
import os
from reportlab.lib.pagesizes import A4
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.styles import getSampleStyleSheet
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Preformatted

def create_pdf():
    # Используем системные шрифты из Windows
    arial_path = "C:/Windows/Fonts/arial.ttf"
    courier_path = "C:/Windows/Fonts/cour.ttf"  # Courier New
    
    if not os.path.exists(arial_path):
        print(f"Ошибка: Шрифт Arial не найден по пути {arial_path}")
        return
    
    if not os.path.exists(courier_path):
        print(f"Ошибка: Шрифт Courier New не найден по пути {courier_path}")
        return
    
    # Регистрируем оба шрифта
    pdfmetrics.registerFont(TTFont('Arial', arial_path))
    pdfmetrics.registerFont(TTFont('Courier', courier_path))
    
    doc = SimpleDocTemplate("Qt6_MSVC_Кириллица_Инструкция.pdf", pagesize=A4)
    styles = getSampleStyleSheet()
    
    # Переопределяем стили для поддержки кириллицы
    styles['Normal'].fontName = 'Arial'
    styles['Normal'].fontSize = 10
    styles['Heading1'].fontName = 'Arial'
    styles['Heading1'].fontSize = 16
    styles['Heading2'].fontName = 'Arial'
    styles['Heading2'].fontSize = 13
    styles['Code'].fontName = 'Courier'  # Используем зарегистрированный Courier
    styles['Code'].fontSize = 8
    
    story = []
    
    story.append(Paragraph("Инструкция: Создание Qt6 проекта с русским именем .exe и метаданными", styles['Heading1']))
    story.append(Spacer(1, 12))
    
    story.append(Paragraph("1. Введение и ограничения", styles['Heading2']))
    story.append(Paragraph("При использовании связки qmake + MSVC + Windows возникают проблемы с кодировкой автогенерируемых .rc файлов (UTF-8 без BOM читается как CP1251) и обработкой пробелов в именах целей сборщиком nmake.", styles['Normal']))
    story.append(Spacer(1, 12))
    
    story.append(Paragraph("2. Файл version.rc", styles['Heading2']))
    rc_code = """#include <winver.h>
#pragma code_page(65001)
VS_VERSION_INFO VERSIONINFO
    FILEVERSION 1,0,0,1
    PRODUCTVERSION 1,0,0,1
    FILEFLAGSMASK 0x3fL
    FILEOS 0x40004L
    FILETYPE 0x1L
    FILESUBTYPE 0x0L
BEGIN
    BLOCK "StringFileInfo"
    BEGIN
        BLOCK "041904b0"
        BEGIN
            VALUE "CompanyName", "ООО \\"Моя Компания\\""
            VALUE "FileDescription", "Моя программа"
            VALUE "FileVersion", "1.0.0.1"
            VALUE "LegalCopyright", "© 2026 Моя Компания"
            VALUE "OriginalFilename", "Моя программа.exe"
            VALUE "ProductName", "Моя программа"
            VALUE "ProductVersion", "1.0.0.1"
        END
    END
    BLOCK "VarFileInfo"
    BEGIN
        VALUE "Translation", 0x0419, 0x04B0
    END
END"""
    story.append(Preformatted(rc_code, styles['Code']))
    story.append(Spacer(1, 12))

    story.append(Paragraph("3. Настройка .pro файла", styles['Heading2']))
    pro_code = """QT += core gui widgets
RC_FILE = version.rc
TARGET = MyApp
TEMPLATE = app
msvc {
    QMAKE_CXXFLAGS += /utf-8
    QMAKE_CFLAGS += /utf-8
}
SOURCES += main.cpp
win32 {
    QMAKE_POST_LINK += $$quote(cmd /c move /Y \\"$${OUT_PWD}\\\\$${TARGET}.exe\\" \\"$${OUT_PWD}\\\\Моя программа.exe\\")
}"""
    story.append(Preformatted(pro_code, styles['Code']))
    story.append(Spacer(1, 12))
    
    story.append(Paragraph("4. Сборка", styles['Heading2']))
    story.append(Paragraph("1. Очистите проект (удалите папку build).", styles['Normal']))
    story.append(Paragraph("2. Запустите qmake (ПКМ по проекту -> Запустить qmake).", styles['Normal']))
    story.append(Paragraph("3. Пересоберите проект.", styles['Normal']))
    story.append(Spacer(1, 12))
    
    story.append(Paragraph("5. Проверка результата", styles['Heading2']))
    story.append(Paragraph("Найдите файл 'Моя программа.exe' в папке сборки. Нажмите ПКМ -> Свойства -> вкладка 'Подробно'. Все поля должны отображаться на русском языке.", styles['Normal']))

    doc.build(story)
    print("PDF файл 'Qt6_MSVC_Кириллица_Инструкция.pdf' успешно создан!")
    print(f"Файл сохранен в: {os.path.abspath('Qt6_MSVC_Кириллица_Инструкция.pdf')}")

if __name__ == "__main__":
    create_pdf()