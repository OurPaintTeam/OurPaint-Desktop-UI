#include <Application/UIManager.h>

#include <QApplication>

int main(int argc, char **argv) {
    QApplication application(argc, argv);
    UI::UIManager manager;
    return 0;
}
