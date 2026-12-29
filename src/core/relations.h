#pragma once
// relations.h — what CDClient columns refer to. The database itself does not say.
//
// The list was made from the column names and checked against 1.10.64: nearly every value is
// found in the parent table. Where some are not, those rows are broken in the game's own data.

#include "db_manager.h"
#include "locale_file.h"

#include <QString>
#include <functional>
#include <map>
#include <optional>

namespace resource_manager {

struct Relation {
    const char *table, *column;          // the column that refers ...
    const char *parent, *parent_column;  // ... to this one
    bool first = false;                  // a text that begins with the number: "155,0.4"
};
const std::vector<Relation>& relations();
// The number of the relation in SQL; 0 for a text that begins with a name.
std::string number_of(const Relation& r);
const Relation* relation_of(const std::string& table, const std::string& column);

// A column that refers to one table or another, depending on a second column of its row: the target
// of a mission task is an activity when taskType is 2. To add one, add a line to the list; showing,
// going there, "used by", broken references, the forms and new numbers all read it. Where two lines
// fit a row the first one counts, so an exception stands before its rule.
struct ConditionalRelation {
    const char *table, *column;
    const char* by;         // the other column ...
    std::vector<int> is;    // ... and the values with which this one refers to the parent
    const char *parent, *parent_column;
    bool list = false;      // a text with several numbers
    const char* also = nullptr;  // numbers that the parent lacks are of this table
    const char* also_column = nullptr;
    const char* by2 = nullptr;   // a second condition
    std::vector<int> is2 = {};
};
const std::vector<ConditionalRelation>& conditional_relations();

// Another cell of the same row; invalid if it is NULL or not known.
using Cell = std::function<QVariant(const std::string& column)>;
Cell cells_of(const RowValues& row);
// The row a query is at, with these columns from its column "first" on
Cell cells_of(DbManager& db, sqlite3_stmt* s, const std::vector<std::string>& columns, int first);
bool applies(const ConditionalRelation& r, const Cell& cell);
const ConditionalRelation* conditional_relation_of(const std::string& table, const std::string& column, const Cell& cell);
// applies(), and no line before it does
bool counts(const ConditionalRelation& r, const Cell& cell);

// What a cell refers to, by any of the lists here.
struct Target {
    const char *parent, *parent_column;
    bool list = false;
    const char *also = nullptr, *also_column = nullptr;
    bool first = false;  // only the number that the text begins with
};
std::optional<Target> target_of(const std::string& table, const std::string& column, const Cell& cell);
// The numbers in a cell that can be of a thing: above 0, and no part of a word.
inline constexpr const char* kNumberInText = "(?<![\\w-])\\d+(?!\\w)";
std::vector<qlonglong> numbers_in(const QVariant& value);
std::vector<qlonglong> numbers_in(const QVariant& value, const Target& to);
// The rows whose column names this thing.
std::vector<qlonglong> rows_naming(DbManager& db, const ConditionalRelation& r, const std::string& parent, qlonglong number);

// A column whose values are fixed kinds with a list of their own in the database, or in those of
// older clients. The numbers belong to the program: they never change, and a list may lack some.
struct ValueList { const char *table, *column, *list, *key; };
const std::vector<ValueList>& value_lists();
const ValueList* value_list_of(const std::string& table, const std::string& column);

// ComponentsRegistry.component_type. table: where component_id is found, or "" when the
// component has no data of its own. Matched by which table holds the ids in 1.10.64, and where
// several do, by what the rows say.
struct ComponentType { int type; const char *name, *table, *key; };
const std::vector<ComponentType>& component_types();
const ComponentType* component_type(int type);

// Factions have no names in the client's database. These are LEGO's own notes, shortened; empty
// for the others.
const char* faction_name(int faction);

// The names of things: from the row itself, or from the client's locale.xml when loaded.
class Names {
public:
    explicit Names(DbManager& db) : db_(db) {}

    LocaleFile& locale() { return locale_; }
    // Which language names are shown in; empty = the first one of the file.
    void set_language(const QString& language) { language_ = language; }
    const QString& language() const { return language_; }
    QString phrase(const QString& id) const { return locale_.text(id, language_); }

    // The name of a row by its table and key, or empty.
    QString name(const std::string& table, qlonglong key);
    // Every key of a table with its name, in one query.
    std::map<qlonglong, QString> all(const std::string& table, const std::string& key);
    // What a cell refers to: "Objects 1727: Stromling", "Objects 1727: not there", or empty. Some
    // columns need the rest of the row for that.
    QString meaning(const std::string& table, const std::string& column, const QVariant& value, const Cell& cell = {});
    // What the value of a column with fixed kinds stands for: in the words of the database's own list
    // if it has one, then in those of the program where they differ.
    QString kind(const std::string& table, const std::string& column, const QVariant& value);
    QString component(int type) { return kind("ComponentsRegistry", "component_type", type); }

private:
    QString thing(const char* parent, const char* parent_column, qlonglong key);  // empty: the table is not there

    DbManager& db_;
    LocaleFile locale_;
    QString language_;
};

} // namespace resource_manager
