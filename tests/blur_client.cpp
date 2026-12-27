#include <KWindowEffects>

#include <QApplication>
#include <QPainter>
#include <QWidget>

#include <cstdio>

class Window : public QWidget
{
public:
    explicit Window(bool stripes)
        : m_stripes(stripes)
    {
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        if (m_stripes) {
            QPainter painter(this);
            for (int x = 0; x < width(); x += 8) {
                painter.fillRect(x, 0, 4, height(), Qt::white);
                painter.fillRect(x + 4, 0, 4, height(), Qt::black);
            }
        }
        if (!m_reported) {
            m_reported = true;
            std::puts("ready");
            std::fflush(stdout);
        }
    }

private:
    const bool m_stripes;
    bool m_reported = false;
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    const QStringList arguments = app.arguments();

    Window window(arguments.contains(QStringLiteral("--stripes")));
    window.setWindowTitle(arguments.contains(QStringLiteral("--stripes")) ? QStringLiteral("blur-test-stripes") : QStringLiteral("blur-test-client"));
    if (!arguments.contains(QStringLiteral("--stripes"))) {
        window.setAttribute(Qt::WA_TranslucentBackground);
    }
    window.resize(300, 200);
    if (arguments.contains(QStringLiteral("--maximized")) || arguments.contains(QStringLiteral("--stripes"))) {
        window.showMaximized();
    } else {
        window.show();
    }
    if (arguments.contains(QStringLiteral("--request-blur"))) {
        KWindowEffects::enableBlurBehind(window.windowHandle(), true);
    }
    return app.exec();
}
