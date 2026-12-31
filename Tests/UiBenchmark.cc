#include <QApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QPushButton>
#include <algorithm>
#ifdef Q_OS_LINUX
#include <sys/resource.h>
#endif

#include "Controls/WidgetName.h"
#include "Widgets/Panels/SettingsPanel.h"
#include "Widgets/ResponsiveToolStripLayout.h"
#include "Widgets/Start/DocumentLoaderWidget.h"

namespace {
constexpr int SERIES = 50;
constexpr int WIDTHS = 1000;
constexpr int MAX_ITEMS = 10000;
constexpr double NANOSECONDS_PER_MS = 1.0e6;

bool measureSettings() {
    constexpr int WARM_UP = 5;
    constexpr int SAMPLES = 100;
    QVector<qint64> create, open, firstSnap;
    for (int i = -WARM_UP; i < SAMPLES; ++i) {
        QElapsedTimer timer;
        timer.start();
        UI::SettingsPanel panel;
        const auto created = timer.nsecsElapsed();
        auto *snap = panel.findChild<QPushButton *>(UI::objectNameFor(UI::WidgetName::SettingsSnapCategoryButton));
        if (!snap) {
            return false;
        }
        timer.restart();
        panel.show();
        QApplication::processEvents();
        const auto opened = timer.nsecsElapsed();
        timer.restart();
        snap->click();
        QApplication::processEvents();
        const auto selected = timer.nsecsElapsed();
        if (!panel.findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::SettingsSnapPage))) {
            return false;
        }
        if (i >= 0) {
            create.append(created);
            open.append(opened);
            firstSnap.append(selected);
        }
    }
    const auto p95 = [](QVector<qint64> &series) {
        std::sort(series.begin(), series.end());
        return series.at(94) / NANOSECONDS_PER_MS;
    };
    qInfo() << "settings samples" << SAMPLES << "create_p95_ms" << p95(create) << "show_p95_ms" << p95(open) << "snap_p95_ms" << p95(firstSnap);
    return true;
}

void measureStrip(int count) {
    QVector<UI::Detail::ToolStripLayoutItem> tools;
    for (int i = 1; i <= count; ++i) {
        tools.append({i % 5 == 0 ? 1 : 28, true, i % 5 == 0, i % 9 != 0});
    }
    QVector<qint64> samples;
    samples.reserve(SERIES);
    QElapsedTimer timer;
    timer.start();
    qint64 checksum = 0;
    for (int sample = 0; sample < SERIES; ++sample) {
        auto start = timer.nsecsElapsed();
        UI::Detail::ResponsiveToolStripLayout layout(tools, 4, 30);
        for (int width = 0; width < WIDTHS; ++width) {
            checksum += layout.overflowCountForWidth(width);
        }
        samples.append(timer.nsecsElapsed() - start);
    }
    auto elapsed = timer.nsecsElapsed();
    std::sort(samples.begin(), samples.end());
    const auto percentile = [&](int p) { return samples.at((p * SERIES + 99) / 100 - 1) / NANOSECONDS_PER_MS; };
    qInfo() << "tools" << count << "total_ms" << elapsed / NANOSECONDS_PER_MS << "checksum" << checksum << "batch_p50_ms" << percentile(50) << "batch_p95_ms"
            << percentile(95) << "batch_p99_ms" << percentile(99);
}

bool measureProjects(int count) {
    UI::DocumentLoaderWidget loader;
    loader.resize(360, 680);
    loader.show();
    QApplication::processEvents();
    QVector<UI::DocumentFileInfo> files;
    for (int i = 0; i < count; ++i) {
        files.append({QStringLiteral("Drawing %1").arg(i), QStringLiteral("/docs/%1.ourp").arg(i)});
    }
    QElapsedTimer timer;
    timer.start();
    loader.setDocuments(files);
    QApplication::processEvents();
    auto load = timer.nsecsElapsed() / NANOSECONDS_PER_MS;
    auto *search = loader.findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::ProjectSearchInput));
    if (!search) {
        return false;
    }
    auto widgets = loader.findChildren<QWidget *>().size();
    timer.restart();
    search->setText(QStringLiteral("Drawing 98"));
    QApplication::processEvents();
    auto filter = timer.nsecsElapsed() / NANOSECONDS_PER_MS;
    qInfo() << "projects" << count << "load_ms" << load << "filter_ms" << filter << "widgets" << widgets;
#ifdef Q_OS_LINUX
    struct rusage usage {};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        qInfo() << "peak_process_rss_kib" << usage.ru_maxrss;
    }
#endif
    return true;
}
}  // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    if (app.arguments().value(1) == QStringLiteral("settings")) {
        return measureSettings() ? 0 : 1;
    }
    int count = app.arguments().value(1).toInt();
    if (count < 1 || count > MAX_ITEMS) {
        qWarning() << "Pass an item count from 1 to" << MAX_ITEMS;
        return 2;
    }
    qInfo() << "Qt" << qVersion() << "platform" << app.platformName() << "DPR" << app.devicePixelRatio();
    measureStrip(count);
    return measureProjects(count) ? 0 : 1;
}
