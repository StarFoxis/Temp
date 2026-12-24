#include "mainwindow.h"

#include <QPainter>
#include <QSvgRenderer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QApplication>
#include <QPixmap>
#include <QFile>
#include <QDebug>

// =====================================================================
// Реализация CurrentColorIconEngine (теперь использует подмену строк)
// =====================================================================
CurrentColorIconEngine::CurrentColorIconEngine(const QString& svgPath,
                                               const QColor& color)
    : m_svgPath(svgPath), m_color(color)
{
    // Загружаем SVG как текст и подменяем цвет-плейсхолдер
    QFile file(svgPath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString svgContent = QString::fromUtf8(file.readAll());
        file.close();

        // Заменяем плейсхолдер на реальный цвет
        const QString placeholderColor = "#FF00FF"; // магента — цвет-плейсхолдер
        QString newColorHex = color.name(QColor::HexRgb);
        svgContent.replace(placeholderColor, newColorHex, Qt::CaseInsensitive);

        // Создаем рендерер из измененного содержимого
        m_renderer = new QSvgRenderer(svgContent.toUtf8());
    }
}

CurrentColorIconEngine::~CurrentColorIconEngine()
{
    delete m_renderer;
}

void CurrentColorIconEngine::paint(QPainter *painter, const QRect &rect,
                                   QIcon::Mode /*mode*/, QIcon::State /*state*/)
{
    if (!m_renderer || !m_renderer->isValid())
        return;

    m_renderer->render(painter, rect);
}

QPixmap CurrentColorIconEngine::pixmap(const QSize &size, QIcon::Mode mode,
                                       QIcon::State state)
{
    QPixmap pm(size);
    pm.fill(Qt::transparent);

    QPainter painter(&pm);
    paint(&painter, QRect(QPoint(0, 0), size), mode, state);
    return pm;
}

QIconEngine *CurrentColorIconEngine::clone() const
{
    return new CurrentColorIconEngine(m_svgPath, m_color);
}

// =====================================================================
// Реализация MainWindow
// =====================================================================
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    m_currentColor(Qt::red)
{
    auto *central = new QWidget(this);
    setCentralWidget(central);

    auto *mainLayout = new QVBoxLayout(central);

    // Слайдер для управления цветом (Hue)
    auto *sliderLayout = new QHBoxLayout();
    sliderLayout->addWidget(new QLabel("Цвет (Hue):"));
    m_hueSlider = new QSlider(Qt::Horizontal);
    m_hueSlider->setRange(0, 359);
    m_hueSlider->setValue(0); // красный
    sliderLayout->addWidget(m_hueSlider);
    mainLayout->addLayout(sliderLayout);

    // Способ А: прямой рендер через QPainter (с подменой строк)
    mainLayout->addWidget(new QLabel("Способ А — прямой рендер (подмена строк):"));
    m_directLabel = new QLabel();
    m_directLabel->setFixedSize(128, 128);
    m_directLabel->setStyleSheet("background: #2b2b2b;");
    mainLayout->addWidget(m_directLabel, 0, Qt::AlignCenter);

    // Способ Б: через кастомный QIconEngine (с подменой строк)
    mainLayout->addWidget(new QLabel("Способ Б — через кастомный QIconEngine:"));
    m_iconLabel = new QLabel();
    m_iconLabel->setFixedSize(128, 128);
    m_iconLabel->setStyleSheet("background: #2b2b2b;");
    mainLayout->addWidget(m_iconLabel, 0, Qt::AlignCenter);

    // Пример использования в QPushButton
    m_button = new QPushButton("Кнопка с иконкой");
    m_button->setFixedSize(200, 50);
    mainLayout->addWidget(m_button, 0, Qt::AlignCenter);

    connect(m_hueSlider, &QSlider::valueChanged,
            this, &MainWindow::onHueChanged);

    // Первоначальная отрисовка
    renderDirect();
    renderViaIcon();

    setWindowTitle("SVG перекраска в Qt");
    resize(400, 550);
}

MainWindow::~MainWindow() = default;

void MainWindow::onHueChanged(int value)
{
    // Преобразуем Hue в QColor
    m_currentColor = QColor::fromHsv(value, 255, 255);
    renderDirect();
    renderViaIcon();
}

// =====================================================================
// Способ А: подмена строк в SVG
// =====================================================================
void MainWindow::renderDirect()
{
    const QString svgPath = QCoreApplication::applicationDirPath() + QStringLiteral("/icons/heart.svg");

    // Загружаем SVG как текст
    QFile file(svgPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Не удалось открыть SVG:" << svgPath;
        return;
    }

    QString svgContent = QString::fromUtf8(file.readAll());
    file.close();

    // Заменяем цвет-плейсхолдер на нужный цвет
    const QString placeholderColor = "#FF00FF"; // магента
    QString newColorHex = m_currentColor.name(QColor::HexRgb);
    svgContent.replace(placeholderColor, newColorHex, Qt::CaseInsensitive);

    // Создаем рендерер из измененного содержимого
    QSvgRenderer renderer(svgContent.toUtf8());
    if (!renderer.isValid()) {
        qWarning() << "Ошибка парсинга SVG";
        return;
    }

    QPixmap pixmap(128, 128);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    renderer.render(&painter);

    m_directLabel->setPixmap(pixmap);
}

// =====================================================================
// Способ Б: через кастомный QIconEngine
// =====================================================================
void MainWindow::renderViaIcon()
{
    const QString svgPath = QCoreApplication::applicationDirPath() + QStringLiteral("/icons/heart.svg");

    // Создаём иконку с нашим кастомным движком
    QIcon icon(new CurrentColorIconEngine(svgPath, m_currentColor));

    // Показываем в QLabel
    m_iconLabel->setPixmap(icon.pixmap(128, 128));

    // Устанавливаем иконку в кнопку
    m_button->setIcon(icon);
    m_button->setIconSize(QSize(32, 32));
}