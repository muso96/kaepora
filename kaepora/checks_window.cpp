#include "checks_window.h"

#include "bytes.h"
#include "tracker.h"

#include <QHeaderView>
#include <QLabel>
#include <QThread>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <iterator>

#include <map>
#include <memory>
#include <ranges>
#include <span>

constexpr char Title[] = "Kaepora Checks in Logic";
constexpr char Waiting[] = "Waiting for a game to start.";

static std::vector<SavedValue> Watched(const LogicItems& items, const DoneChecks& done, const DoneChecks& shops,
                                       const DoneChecks& progress) {
    std::vector<SavedValue> values = items.values();
    values.insert(values.end(), done.values().begin(), done.values().end());
    values.insert(values.end(), shops.values().begin(), shops.values().end());
    values.insert(values.end(), progress.values().begin(), progress.values().end());
    values.push_back(MenuState);
    values.push_back(Scene);
    return values;
}

ChecksWindow::ChecksWindow(quint16 port, std::string seed, SeedSettings settings,
                           std::map<std::string, std::string> shopGoods)
    : seed(std::move(seed)), settings(std::move(settings)), shopGoods(std::move(shopGoods)),
      values(Watched(items, doneChecks, shopTalks, progress)), status(new QLabel(Waiting)), list(new QTreeWidget),
      watch(port, values) {
    setWindowTitle(Title);
    status->setWordWrap(true);
    list->setHeaderHidden(true);
    list->setRootIsDecorated(true);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(status);
    layout->addWidget(list);
    resize(360, 560);

    connect(&watch, &GameWatch::changed, this, &ChecksWindow::take);
    connect(&watch, &GameWatch::unreadable, this, &ChecksWindow::setStatus);
    watch.start();
}

ChecksWindow::~ChecksWindow() {
    if (calculating != nullptr) {
        calculating->wait();
    }
}

void ChecksWindow::take(const std::vector<quint32>& read) {
    // As the tracker reads it: the title screen ends a game, and a scene in play starts one.
    const quint32 menu = read[read.size() - 2];
    if (menu == Murmur3("Title")) {
        held.reset();
        listedFor.reset();
        inLogic.clear();
        done.clear();
        seenShops.clear();
        list->clear();
        setStatus(Waiting);
        return;
    }
    if (menu != Murmur3("None") || read.back() == Murmur3("")) {
        return;
    }
    const std::span<const quint32> flags = std::span(read).subspan(items.values().size());
    std::set<std::string> doneNow = doneChecks.done(flags.first(doneChecks.values().size()));
    std::set<std::string> seenNow =
        shopTalks.done(flags.subspan(doneChecks.values().size(), shopTalks.values().size()));
    const std::set<std::string> steps =
        progress.done(flags.subspan(doneChecks.values().size() + shopTalks.values().size(), progress.values().size()));
    held = Basis{ items.held(std::span(read).first(items.values().size())), { steps.begin(), steps.end() } };
    if (doneNow != done || seenNow != seenShops) {
        done = std::move(doneNow);
        seenShops = std::move(seenNow);
        if (listedFor) {
            showChecks();
        }
    }
    calculate();
}

void ChecksWindow::calculate() {
    if (calculating != nullptr || !held || held == listedFor) {
        return;
    }
    auto result = std::make_shared<std::vector<CheckInLogic>>();
    auto junkGoods = std::make_shared<std::set<std::string>>();
    auto error = std::make_shared<QString>();
    std::vector<std::string> goods;
    std::ranges::copy(std::views::values(shopGoods), std::back_inserter(goods));
    calculating = QThread::create([seed = seed, settings = settings, for_ = *held, goods, result, junkGoods, error] {
        try {
            *result = ChecksInLogic(seed, settings, for_.held, for_.steps);
            *junkGoods = JunkAmong(goods);
        } catch (const std::exception& e) { *error = QString::fromUtf8(e.what()); }
    });
    calculating->setParent(this);
    connect(calculating, &QThread::finished, this, [this, for_ = *held, result, junkGoods, error] {
        calculating->deleteLater();
        calculating = nullptr;
        listedFor = for_;
        if (error->isEmpty()) {
            inLogic = std::move(*result);
            junk = std::move(*junkGoods);
            showChecks();
        } else {
            setStatus("The list cannot be worked out: " + *error);
        }
        // What Link holds may have changed while it ran.
        calculate();
    });
    calculating->start();
}

void ChecksWindow::showChecks() {
    list->clear();
    std::map<std::string, QTreeWidgetItem*> areas;
    size_t shown = 0;
    for (const CheckInLogic& check : inLogic) {
        if (done.contains(check.name)) {
            continue;
        }
        // A shop's slot is "<shop> Item <number>".
        std::string text = check.name;
        const size_t slot = check.name.rfind(" Item ");
        const auto goods = shopGoods.find(check.name);
        if (slot != std::string::npos && goods != shopGoods.end() && seenShops.contains(check.name.substr(0, slot))) {
            if (junk.contains(goods->second)) {
                continue;
            }
            text += ": " + goods->second;
        }
        ++shown;
        QTreeWidgetItem*& area = areas[check.area];
        if (area == nullptr) {
            area = new QTreeWidgetItem(list);
            area->setData(0, Qt::UserRole, QString::fromStdString(check.area));
        }
        new QTreeWidgetItem(area, { QString::fromStdString(text) });
    }
    for (QTreeWidgetItem* area : std::views::values(areas)) {
        area->setText(0, QString("%1 (%2)").arg(area->data(0, Qt::UserRole).toString()).arg(area->childCount()));
    }
    list->sortItems(0, Qt::AscendingOrder);
    list->expandAll();
    setStatus(shown == 1 ? "1 check in logic." : QString("%1 checks in logic.").arg(shown));
    emit listed();
}

void ChecksWindow::setStatus(const QString& text) {
    status->setText(text);
}
