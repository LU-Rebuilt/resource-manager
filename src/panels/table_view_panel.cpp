#include "table_view_panel.h"
#include "core/columns.h"
#include "picker.h"
#include "picture_dialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <set>

namespace resource_manager {

TableViewPanel::TableViewPanel(Editor& editor, Names& names, QWidget* parent)
    : QWidget(parent), editor_(editor), names_(names), db_(editor.db()) {
    model_ = new TableModel(editor, names, this);
    connect(model_, &TableModel::edit_error, &editor_, &Editor::failed);

    table_filter_ = new QLineEdit;
    table_filter_->setPlaceholderText("Find a table…");
    table_filter_->setClearButtonEnabled(true);
    connect(table_filter_, &QLineEdit::textChanged, this, [this](const QString& text) {
        for (int i = 0; i < table_list_->count(); ++i)
            table_list_->item(i)->setHidden(!table_list_->item(i)->text().contains(text, Qt::CaseInsensitive));
    });
    table_list_ = new QListWidget;
    connect(table_list_, &QListWidget::itemClicked, this,
            [this](QListWidgetItem* item) { load_table(item->text().toStdString()); });

    filter_edit_ = new QLineEdit;
    filter_edit_->setPlaceholderText("Filter rows: any column contains…");
    filter_edit_->setClearButtonEnabled(true);
    // Not on every letter: some tables have 200,000 rows.
    auto* wait = new QTimer(this);
    wait->setSingleShot(true);
    wait->setInterval(300);
    connect(filter_edit_, &QLineEdit::textChanged, wait, qOverload<>(&QTimer::start));
    connect(wait, &QTimer::timeout, this, [this] { on_filter_changed(filter_edit_->text()); });

    table_view_ = new QTableView;
    table_view_->setModel(model_);
    table_view_->horizontalHeader()->setStretchLastSection(true);
    table_view_->horizontalHeader()->setSortIndicatorClearable(true);
    table_view_->horizontalHeader()->setSortIndicator(-1, Qt::AscendingOrder);
    table_view_->setSortingEnabled(true);
    table_view_->setAlternatingRowColors(true);
    table_view_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table_view_, &QTableView::customContextMenuRequested, this, &TableViewPanel::context_menu);

    row_count_label_ = new QLabel("No table loaded");
    auto button = [this](const QString& text, const QString& tip, void (TableViewPanel::*slot)()) {
        auto* b = new QPushButton(text);
        b->setToolTip(tip);
        connect(b, &QPushButton::clicked, this, slot);
        return b;
    };
    auto* bottom = new QHBoxLayout;
    bottom->addWidget(button("Add row", "A new row; every column starts as NULL", &TableViewPanel::add_row));
    bottom->addWidget(button("Duplicate", "Copy the selected rows", &TableViewPanel::duplicate_rows));
    bottom->addWidget(button("Delete", "Delete the selected rows", &TableViewPanel::delete_rows));
    bottom->addWidget(button("Change many…", "One column of the selected rows, or of all shown when fewer than two are selected", &TableViewPanel::change_many));
    bottom->addStretch();
    bottom->addWidget(row_count_label_);
    for (auto signal : {&QAbstractItemModel::rowsInserted, &QAbstractItemModel::rowsRemoved})
        connect(model_, signal, this, &TableViewPanel::update_count);
    connect(model_, &QAbstractItemModel::modelReset, this, &TableViewPanel::update_count);

    auto* left = new QWidget;
    auto* left_layout = new QVBoxLayout(left);
    left_layout->setContentsMargins(0, 0, 0, 0);
    left_layout->addWidget(table_filter_);
    left_layout->addWidget(table_list_);
    auto* right = new QWidget;
    auto* right_layout = new QVBoxLayout(right);
    right_layout->setContentsMargins(0, 0, 0, 0);
    right_layout->addWidget(filter_edit_);
    right_layout->addWidget(table_view_);
    right_layout->addLayout(bottom);
    auto* splitter = new QSplitter(Qt::Horizontal);
    splitter->addWidget(left);
    splitter->addWidget(right);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({220, 1000});
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(splitter);
}

void TableViewPanel::refresh_table_list() {
    table_list_->clear();
    if (!db_.is_open()) return;
    for (const auto& name : db_.table_names())
        if (!name.starts_with("_") && !name.starts_with("sqlite_")) {
            auto* item = new QListWidgetItem(QString::fromStdString(name), table_list_);
            if (const TableHelp* help = help_of(name)) item->setToolTip(help->about);
        }
}

void TableViewPanel::load_table(const std::string& table, const std::string& where, const QString& why) {
    {
        const QSignalBlocker block(filter_edit_);
        filter_edit_->clear();
    }
    shown_where_ = where;
    why_ = why;
    if (table != model_->current_table()) {
        const QSignalBlocker block(table_view_->horizontalHeader());
        table_view_->horizontalHeader()->setSortIndicator(-1, Qt::AscendingOrder);
    }
    const bool other = table != model_->current_table();
    model_->load(table, where);
    if (other) {
        // By the first rows only; at most 300 wide.
        table_view_->horizontalHeader()->setResizeContentsPrecision(50);
        table_view_->resizeColumnsToContents();
        for (int c = 0; c < model_->columnCount(); ++c)
            if (table_view_->columnWidth(c) > 300) table_view_->setColumnWidth(c, 300);
    }
    const auto items = table_list_->findItems(QString::fromStdString(table), Qt::MatchExactly);
    if (!items.isEmpty()) table_list_->setCurrentItem(items.first());
}

void TableViewPanel::show_row(const std::string& table, int64_t rowid) {
    if (table != model_->current_table() || model_->row_of(rowid) < 0) load_table(table);
    select_rowids({rowid});
}

void TableViewPanel::on_filter_changed(const QString& text) {
    if (!db_.is_open() || model_->current_table().empty()) return;
    std::string where;
    if (!text.isEmpty()) {
        std::string needle;
        try {
            needle = db_.encoded(QString(text).replace("'", "''"));
        } catch (const DbError& e) {
            emit status_message(QString::fromUtf8(e.what()));
            return;
        }
        for (const auto& column : db_.column_names(model_->current_table()))
            where += (where.empty() ? "" : " OR ") + ("CAST(" + DbManager::quoted(column) + " AS TEXT) LIKE '%" + needle + "%'");
    }
    if (!shown_where_.empty()) where = where.empty() ? shown_where_ : "(" + shown_where_ + ") AND (" + where + ")";
    model_->load(model_->current_table(), where);
}

void TableViewPanel::update_count() {
    QString text = QString("%1 rows").arg(model_->rowCount());
    if (!why_.isEmpty()) text = why_ + " — " + text;
    row_count_label_->setText(text);
}

std::vector<int64_t> TableViewPanel::selected_rowids() const {
    std::set<int> rows;
    for (const QModelIndex& i : table_view_->selectionModel()->selectedIndexes()) rows.insert(i.row());
    std::vector<int64_t> out;
    for (int r : rows) out.push_back(model_->rowid(r));
    return out;
}

void TableViewPanel::select_rowids(const std::vector<int64_t>& rowids) {
    auto* selection = table_view_->selectionModel();
    selection->clearSelection();
    for (int64_t id : rowids) {
        const int row = model_->row_of(id);
        if (row < 0) continue;
        const QModelIndex at = model_->index(row, 0);
        selection->setCurrentIndex(at, QItemSelectionModel::NoUpdate);
        selection->select(at, QItemSelectionModel::Select | QItemSelectionModel::Rows);
        table_view_->scrollTo(at);
    }
}

void TableViewPanel::add_row() {
    if (model_->current_table().empty()) return;
    if (const auto rowid = editor_.insert(model_->current_table(), {})) select_rowids({*rowid});
}

void TableViewPanel::duplicate_rows() {
    const auto rows = selected_rowids();
    if (rows.empty()) return;
    std::vector<int64_t> made;
    const std::string table = model_->current_table();
    if (editor_.run(QString("Duplicate %1 in %2").arg(rows.size()).arg(QString::fromStdString(table)),
                    [&](Batch& b) { for (int64_t r : rows) made.push_back(b.duplicate(table, r)); }))
        select_rowids(made);
}

void TableViewPanel::delete_rows() {
    const auto rows = selected_rowids();
    if (!rows.empty()) editor_.remove(model_->current_table(), rows);  // can be undone, so no question
}

std::vector<BulkDialog::Column> TableViewPanel::bulk_columns() const {
    std::vector<BulkDialog::Column> out;
    const std::string table = model_->current_table();
    if (table.empty()) return out;
    std::set<int> chosen;
    for (const QModelIndex& i : table_view_->selectionModel()->selectedIndexes()) chosen.insert(i.row());
    if (chosen.size() < 2) {
        chosen.clear();
        for (int r = 0; r < model_->rowCount(); ++r) chosen.insert(chosen.end(), r);
    }
    std::vector<BulkRow> rows;
    for (int r : chosen) {
        QStringList label;  // its first two columns
        for (int c = 0; c < std::min(model_->columnCount(), 2); ++c) label << DbManager::display(model_->value(model_->index(r, c)));
        rows.push_back({table, model_->rowid(r), label.join("  ")});
    }
    for (int c = 0; c < model_->columnCount(); ++c) out.push_back({QString::fromStdString(model_->column(c)), model_->column(c), rows, {}});
    return out;
}

void TableViewPanel::change_many() {
    auto columns = bulk_columns();
    if (columns.empty()) return;
    const QModelIndex at = table_view_->currentIndex();
    BulkDialog dialog(editor_, std::move(columns), QString::fromStdString(model_->current_table()), this);
    if (at.isValid()) dialog.choose(at.column(), {BulkOperation::Kind::Set, {}, {}, {}, {}});
    dialog.exec();
}

void TableViewPanel::context_menu(const QPoint& pos) {
    const QModelIndex at = table_view_->indexAt(pos);
    if (!at.isValid()) return;
    QMenu menu;
    fill_menu(menu, at);
    menu.exec(table_view_->viewport()->mapToGlobal(pos));
}

void TableViewPanel::fill_menu(QMenu& menu, const QModelIndex& at) {
    const std::string table = model_->current_table(), column = model_->column(at.column());
    const QVariant value = model_->value(at);
    const Cell cell_of = [&](const std::string& name) {
        for (int c = 0; c < model_->columnCount(); ++c)
            if (model_->column(c) == name) return model_->value(model_->index(at.row(), c));
        return QVariant();
    };
    std::optional<Target> to = target_of(table, column, cell_of);
    if (const ValueList* kinds = to ? nullptr : value_list_of(table, column)) to = Target{kinds->list, kinds->key};
    if (to && db_.has_table(to->parent)) {
        const int64_t rowid = model_->rowid(at.row());
        if (!to->list)
            menu.addAction(QString("Choose from %1…").arg(to->parent), this, [this, to, table, column, rowid, value] {
                if (const auto key = pick(this, names_, to->parent, to->parent_column, value.toLongLong()))
                    editor_.set(table, rowid, column, *key);
            });
        auto go = [&](const char* parent, const char* key, const QString& what, const QString& numbers) {
            menu.addAction(QString("Go to %1 %2").arg(parent, what), this, [this, parent, key, numbers] {
                load_table(parent, DbManager::quoted(key) + " IN (" + numbers.toStdString() + ")", QString(numbers.contains(',') ? "%1 is one of %2" : "%1 = %2").arg(key, numbers));
            });
        };
        if (to->list) {
            QStringList numbers;
            for (qlonglong n : numbers_in(value)) numbers << QString::number(n);
            const QString what = numbers.size() == 1 ? numbers.front() : QString("(%1)").arg(numbers.size());
            if (!numbers.isEmpty()) {
                go(to->parent, to->parent_column, what, numbers.join(", "));
                if (to->also) go(to->also, to->also_column, what, numbers.join(", "));
            }
        } else if (value.isValid()) {
            const QString number = QString::number(value.toLongLong());
            const bool other = to->also && !db_.first("SELECT 1 FROM " + DbManager::quoted(to->parent) + " WHERE " + DbManager::quoted(to->parent_column) + "=" + number.toStdString() + " LIMIT 1;").isValid();
            go(other ? to->also : to->parent, other ? to->also_column : to->parent_column, value.toString(), number);
        }
        if (names_icon(table, column)) {
            menu.addAction("New picture…", this, [this, table, rowid, column] { ask_new_icon(this, editor_, table, rowid, column); });
            menu.addAction("Save as PNG…", this, [this, table, rowid, column] { save_icon(this, editor_, table, rowid, column); });
        }
        menu.addSeparator();
    }
    // Who refers to this row, by the columns others use for it
    auto* uses = menu.addMenu("Used by");
    std::set<std::string> seen;
    for (const Relation& r : relations()) {
        if (table != r.parent) continue;
        for (int c = 0; c < model_->columnCount(); ++c) {
            if (model_->column(c) != r.parent_column) continue;
            const QVariant key = model_->value(model_->index(at.row(), c));
            if (!key.isValid() || !db_.has_table(r.table)) continue;
            const std::string where = DbManager::quoted(r.column) + " = " + std::to_string(key.toLongLong());
            int count = 0;
            try {
                count = db_.first("SELECT COUNT(*) FROM " + DbManager::quoted(r.table) + " WHERE " + where + ";").toInt();
            } catch (const DbError&) {}  // a version without that column
            if (count == 0) continue;
            uses->addAction(QString("%1.%2 (%3)").arg(r.table, r.column).arg(count), this, [this, r, where, key] {
                load_table(r.table, where, QString("%1 = %2").arg(r.column, key.toString()));
            });
        }
    }
    auto key_of = [&](const std::string& key) { return cell_of(key).toLongLong(); };
    for (const ConditionalRelation& r : conditional_relations()) {
        const bool other = r.also && table == r.also;
        if (table != r.parent && !other) continue;
        const char* key = other ? r.also_column : r.parent_column;
        const qlonglong number = key_of(key);
        const auto rows = rows_naming(db_, r, table, number);
        if (rows.empty()) continue;
        QStringList kinds, ids;
        for (int k : r.is) kinds << QString::number(k);
        for (qlonglong row : rows) ids << QString::number(row);
        uses->addAction(QString("%1.%2 (%3), %4 %5").arg(r.table, r.column).arg(rows.size()).arg(r.by, kinds.join(", ")), this, [this, r, ids, number] {
            load_table(r.table, "rowid IN (" + ids.join(",").toStdString() + ")", QString("%1 names %2").arg(r.column).arg(number));
        });
    }
    for (const ValueList& v : value_lists()) {
        if (table != v.list || !db_.has_table(v.table)) continue;
        const std::string where = DbManager::quoted(v.column) + " = " + std::to_string(key_of(v.key));
        const int count = db_.first("SELECT COUNT(*) FROM " + DbManager::quoted(v.table) + " WHERE " + where + ";").toInt();
        if (count) uses->addAction(QString("%1.%2 (%3)").arg(v.table, v.column).arg(count), this, [this, v, where] { load_table(v.table, where, QString::fromStdString(where)); });
    }
    uses->setEnabled(!uses->isEmpty());
    if (!shown_where_.empty()) menu.addAction("Show all rows", this, [this] { load_table(model_->current_table()); });
    menu.addSeparator();
    const QPersistentModelIndex cell(at);
    auto* null_action = menu.addAction("Set to NULL", this, [this, cell] { if (cell.isValid()) model_->set_null(cell); });
    null_action->setEnabled(value.isValid() && (model_->flags(at) & Qt::ItemIsEditable));
    menu.addAction("Duplicate rows", this, &TableViewPanel::duplicate_rows);
    menu.addAction("Delete rows", this, &TableViewPanel::delete_rows);
}

} // namespace resource_manager
