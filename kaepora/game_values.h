#pragma once

#include <QJsonObject>
#include <QTcpSocket>

#include <map>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

constexpr quint16 DebugServerPort = 21198;

// Bool64bitKey is a place's flag, named by its placement's 64-bit hash in decimal: a Gold Skulltula's or a loose item's
// taking.
enum class ValueType { Bool, Int, Enum, String64, Bool64bitKey };

struct SavedValue {
    // Or, for a value the game names nowhere, 0x and its hash in eight hex digits.
    std::string name;
    ValueType type;
    // A value of the mod's own that a seed may leave out, such as a cow's claim, reads as 0 where the game lacks it.
    bool mayLack = false;
};

// what() is a sentence a player can read.
struct GameUnreadable : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Its calls block.
class GameValues {
public:
    explicit GameValues(quint16 port);

    // A Bool or a Bool64bitKey as 0 or 1, an Int as its 32 bits, an Enum as its choice's hash, and a String64 as its
    // text's hash.
    std::vector<quint32> read(std::span<const SavedValue> values);

private:
    QJsonObject call(const QString& method, const QJsonObject& params);
    QByteArray readMemory(quint64 address, qsizetype size);
    // Each nothing where the game holds no such value.
    std::optional<quint64> indexOf(const SavedValue& value, const char* head);
    std::optional<quint64> placeIndexOf(const SavedValue& value, quint64 count, quint64 entries);

    QTcpSocket socket;
    int lastId = 0;
    quint64 program;
    struct Indexes {
        quint64 manager;
        std::map<ValueType, std::unordered_map<quint32, quint32>> byHash;
        std::unordered_map<quint64, quint32> places;
    } indexes{};
};
