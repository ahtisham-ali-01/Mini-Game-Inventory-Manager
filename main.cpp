// Mini Game Inventory Manager - Qt Widgets driver.
// The same weapons are kept in three structures so they can be compared:
// Doubly Linked List, AVL Tree and Hash Table (see structures.hpp).
#include <QtWidgets>
#include <cstring>
#include "benchmark.hpp"

static QString q(const std::string& s) { return QString::fromStdString(s); }

struct UndoAction { bool wasAdd = true; Weapon weapon; };
struct Mission { std::string title; int reward = 0; };

class MainWindow : public QMainWindow {
    LinkedList list;                 // also gives the display order
    AVLTree tree;
    HashTable hash;
    Stack<UndoAction> undoStack;
    Queue<Mission> missions;

    QTableWidget* table;
    QLabel* info;
    QLineEdit* fields[7];            // id, name, category, damage, price, level, qty
    QLineEdit* searchBox;
    QString nameFilter;
    int page = 0, gold = 500;
    static const int PAGE = 500;

    // ----- keep the three structures in step -----
    bool addEverywhere(const Weapon& w) {
        if (!tree.insert(w)) return false;          // O(log n) duplicate check
        list.append(w);
        hash.insert(w);
        return true;
    }
    bool removeEverywhere(int id) {
        if (!list.erase(id)) return false;
        tree.erase(id);
        hash.erase(id);
        return true;
    }
    void clearAll() {
        list.clear(); tree.clear(); hash.clear(); undoStack.clear();
        page = 0; nameFilter.clear();
    }

    void refresh() {
        table->setRowCount(0);
        int matches = 0;
        for (auto* p = list.first(); p; p = p->next) {
            const Weapon& w = p->data;
            if (!nameFilter.isEmpty() && !q(w.name).contains(nameFilter, Qt::CaseInsensitive)) continue;
            if (matches >= page * PAGE && matches < (page + 1) * PAGE) {
                int row = table->rowCount();
                table->insertRow(row);
                const QStringList v = values(w);
                for (int c = 0; c < 7; ++c) table->setItem(row, c, new QTableWidgetItem(v[c]));
            }
            ++matches;
        }
        info->setText(QString("Total: %1   |   Shown matches: %2   |   Page %3   |   AVL height: %4   |   Hash load: %5")
                      .arg(list.size()).arg(matches).arg(page + 1).arg(tree.height()).arg(hash.loadFactor(), 0, 'f', 2));
    }
    static QStringList values(const Weapon& w) {
        return { QString::number(w.id), q(w.name), q(w.category), QString::number(w.damage),
                 QString::number(w.price), QString::number(w.level), QString::number(w.quantity) };
    }
    static bool parse(const QStringList& f, Weapon& w) {
        if (f.size() != 7) return false;
        bool ok[5];
        w.id = f[0].toInt(&ok[0]);
        w.name = f[1].trimmed().toStdString();
        w.category = f[2].trimmed().toStdString();
        w.damage = f[3].toInt(&ok[1]);
        w.price = f[4].toInt(&ok[2]);
        w.level = f[5].toInt(&ok[3]);
        w.quantity = f[6].toInt(&ok[4]);
        for (bool b : ok) if (!b) return false;
        return w.id > 0 && !w.name.empty() && !w.category.empty()
               && w.damage >= 0 && w.price >= 0 && w.level >= 1 && w.quantity >= 0;
    }
    bool readForm(Weapon& w) {
        QStringList f;
        for (auto* e : fields) f << e->text();
        if (parse(f, w) && !f[1].contains('|') && !f[2].contains('|')) return true;
        QMessageBox::warning(this, "Invalid input", "Fill all fields with valid values.");
        return false;
    }
    void message(const QString& text) { QMessageBox::information(this, "Inventory", text); }

    // ----- actions -----
    void add() {
        Weapon w;
        if (!readForm(w)) return;
        if (!addEverywhere(w)) return message("That ID already exists.");
        undoStack.push({true, w});
        refresh();
    }
    void update() {
        Weapon w;
        if (!readForm(w)) return;
        Weapon* a = list.find(w.id);
        if (!a) return message("ID not found.");
        *a = w;
        *tree.find(w.id) = w;
        *hash.find(w.id) = w;
        refresh();
    }
    void removeWeapon() {
        int id = fields[0]->text().toInt();
        Weapon* found = hash.find(id);
        if (!found) return message("ID not found.");
        Weapon copy = *found;
        removeEverywhere(id);
        undoStack.push({false, copy});
        refresh();
    }
    void undo() {
        UndoAction a;
        if (!undoStack.pop(a)) return message("Nothing to undo.");
        if (a.wasAdd) removeEverywhere(a.weapon.id);
        else addEverywhere(a.weapon);
        refresh();
    }
    void search() {
        QString text = searchBox->text().trimmed();
        bool isId = false;
        int id = text.toInt(&isId);
        nameFilter = isId ? QString() : text;
        page = 0;
        refresh();
        if (!isId) return;
        QElapsedTimer t;
        t.start(); Weapon* a = list.find(id); qint64 listNs = t.nsecsElapsed();
        t.start(); tree.find(id);             qint64 treeNs = t.nsecsElapsed();
        t.start(); hash.find(id);             qint64 hashNs = t.nsecsElapsed();
        if (a) {
            const QStringList v = values(*a);
            for (int i = 0; i < 7; ++i) fields[i]->setText(v[i]);
        }
        message(QString("%1\n\nLinked list: %2 ns\nAVL tree: %3 ns\nHash table: %4 ns")
                .arg(a ? "Found: " + q(a->name) : QString("Not found"))
                .arg(listNs).arg(treeNs).arg(hashNs));
    }
    void generate() {
        bool ok = false;
        int n = QInputDialog::getInt(this, "Generate", "Number of records:", 100000, 1, 1000000, 10000, &ok);
        if (!ok) return;
        clearAll();
        for (int i = 1; i <= n; ++i) addEverywhere(makeWeapon(i));
        refresh();
    }
    void saveFile() {
        QString path = QFileDialog::getSaveFileName(this, "Save", "weapons.txt", "Text (*.txt)");
        if (path.isEmpty()) return;
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return message("Cannot write file.");
        QTextStream out(&file);
        for (auto* p = list.first(); p; p = p->next) out << values(p->data).join('|') << '\n';
    }
    void loadFile() {
        QString path = QFileDialog::getOpenFileName(this, "Load", "", "Text (*.txt *.csv);;All (*)");
        if (path.isEmpty()) return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return message("Cannot open file.");
        clearAll();
        QTextStream in(&file);
        int skipped = 0;
        while (!in.atEnd()) {
            Weapon w;
            if (!parse(in.readLine().split('|'), w) || !addEverywhere(w)) ++skipped;
        }
        refresh();
        message(QString("Loaded %1 records, skipped %2 lines.").arg(list.size()).arg(skipped));
    }
    void benchmark() {
        QString path = QFileDialog::getSaveFileName(this, "Save results", "results.csv", "CSV (*.csv)");
        if (path.isEmpty()) return;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        auto results = runBenchmarks(QFile::encodeName(path).constData());
        QApplication::restoreOverrideCursor();
        QString text = "N | structure | build ms | 10k search ms | 10k mixed ms | MB\n";
        for (const Result& r : results)
            text += QString("%1 | %2 | %3 | %4 | %5 | %6\n").arg(r.n).arg(r.structure)
                    .arg(r.buildMs, 0, 'f', 2).arg(r.searchMs, 0, 'f', 2)
                    .arg(r.mixedMs, 0, 'f', 2).arg(r.peakMB, 0, 'f', 2);
        message(text);
    }
    void addMission() {
        bool ok = false;
        QString title = QInputDialog::getText(this, "Mission", "Title:", QLineEdit::Normal, "Collect crystals", &ok);
        if (ok && !title.trimmed().isEmpty()) missions.enqueue({title.toStdString(), 100});
    }
    void nextMission() {
        Mission m;
        if (!missions.dequeue(m)) return message("No missions waiting.");
        gold += m.reward;
        message(QString("Completed: %1\nGold: %2").arg(q(m.title)).arg(gold));
    }

public:
    MainWindow() {
        setWindowTitle("Mini Game Inventory Manager");
        resize(1100, 700);
        auto* central = new QWidget;
        setCentralWidget(central);
        auto* layout = new QVBoxLayout(central);
        info = new QLabel;
        layout->addWidget(info);

        const QStringList headers = {"ID", "Name", "Category", "Damage", "Price", "Level", "Qty"};
        table = new QTableWidget(0, 7);
        table->setHorizontalHeaderLabels(headers);
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(table, 1);

        auto* form = new QHBoxLayout;
        for (int i = 0; i < 7; ++i) {
            fields[i] = new QLineEdit;
            fields[i]->setPlaceholderText(headers[i]);
            form->addWidget(fields[i]);
        }
        layout->addLayout(form);

        searchBox = new QLineEdit;
        searchBox->setPlaceholderText("Search by ID or name, then press Enter");
        layout->addWidget(searchBox);
        connect(searchBox, &QLineEdit::returnPressed, this, [this] { search(); });

        auto* grid = new QGridLayout;
        layout->addLayout(grid);
        int k = 0;
        auto button = [&](const QString& text, auto action) {
            auto* b = new QPushButton(text);
            grid->addWidget(b, k / 7, k % 7);
            ++k;
            connect(b, &QPushButton::clicked, this, action);
        };
        button("Add", [this] { add(); });
        button("Update", [this] { update(); });
        button("Delete", [this] { removeWeapon(); });
        button("Undo", [this] { undo(); });
        button("Search", [this] { search(); });
        button("Sort by damage", [this] { list.sortByDamage(); page = 0; refresh(); });
        button("Generate data", [this] { generate(); });
        button("Load file", [this] { loadFile(); });
        button("Save file", [this] { saveFile(); });
        button("Run benchmark", [this] { benchmark(); });
        button("Add mission", [this] { addMission(); });
        button("Next mission", [this] { nextMission(); });
        button("Previous page", [this] { if (page > 0) --page; refresh(); });
        button("Next page", [this] { if (table->rowCount() == PAGE) ++page; refresh(); });
        refresh();
    }
};

int main(int argc, char* argv[]) {
    if (argc > 1 && std::strcmp(argv[1], "--bench") == 0) {   // command-line mode
        for (const Result& r : runBenchmarks("results.csv"))
            std::printf("%-10s N=%-6d build %8.2f ms  search %8.2f ms  mixed %8.2f ms  %6.2f MB\n",
                        r.structure, r.n, r.buildMs, r.searchMs, r.mixedMs, r.peakMB);
        return 0;
    }
    QApplication app(argc, argv);
    MainWindow window;
    window.show();
    return app.exec();
}
