#include <KWindowEffects>

#include <QApplication>
#include <QWidget>

#include <cstdio>

class Window : public QWidget
{
protected:
    void paintEvent(QPaintEvent *) override
    {
        if (!m_reported) {
            m_reported = true;
            std::puts("ready");
            std::fflush(stdout);
        }
    }

private:
    bool m_reported = false;
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    Window window;
    window.setWindowTitle(QStringLiteral("blur-test-client"));
    window.setAttribute(Qt::WA_TranslucentBackground);
    window.resize(300, 200);
    window.show();

    if (app.arguments().contains(QStringLiteral("--request-blur"))) {
        KWindowEffects::enableBlurBehind(window.windowHandle(), true);
    }
    return app.exec();
}
