#include <QApplication>
#include <QLabel>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Placeholder shell. The real window arrives once storage is in place --
    // the search core underneath is already built and tested.
    QLabel window("Inkwell\n\nSearch core built and tested.\nUI next.");
    window.setAlignment(Qt::AlignCenter);
    window.setMinimumSize(480, 320);
    window.setWindowTitle("Inkwell");
    window.show();

    return app.exec();
}
