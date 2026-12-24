#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QIconEngine>
#include <QSvgRenderer>
#include <QColor>
#include <QString>
#include <QLabel>
#include <QPushButton>
#include <QSlider>

// =====================================================================
// Кастомный QIconEngine с подменой строк
// =====================================================================
class CurrentColorIconEngine : public QIconEngine
{
public:
    CurrentColorIconEngine(const QString& svgPath, const QColor& color);
    ~CurrentColorIconEngine();

    void paint(QPainter *painter, const QRect &rect,
               QIcon::Mode mode, QIcon::State state) override;
    QPixmap pixmap(const QSize &size, QIcon::Mode mode,
                   QIcon::State state) override;
    QIconEngine *clone() const override;

private:
    QString m_svgPath;
    QColor  m_color;
    QSvgRenderer *m_renderer = nullptr;
};

// =====================================================================
// Главное окно демо
// =====================================================================
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onHueChanged(int value);
    void renderDirect();
    void renderViaIcon();

private:
    QLabel     *m_directLabel;
    QLabel     *m_iconLabel;
    QPushButton *m_button;
    QSlider    *m_hueSlider;
    QColor      m_currentColor;
};

#endif // MAINWINDOW_H