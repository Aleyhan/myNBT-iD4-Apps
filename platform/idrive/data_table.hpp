// SPDX-License-Identifier: GPL-3.0-only
// a table of text cells for an iDrive list (raListModel), as the head unit's framework libraries lay it out
#ifndef PLATFORM_IDRIVE_DATA_TABLE_HPP
#define PLATFORM_IDRIVE_DATA_TABLE_HPP
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/wide_text.hpp"

namespace bmw {
// a cell: the framework frees it through the virtual destructor and copies it through clone
class Variant {
public:
    class IObjectContainer {
    public:
        virtual ~IObjectContainer() {}
        virtual unsigned type() const = 0;
        virtual IObjectContainer* clone() const = 0;
    };
    IObjectContainer* impl;
};

// a text cell; 34 is the framework's type of BasicString<char>
class TextCell : public Variant::IObjectContainer {
public:
    explicit TextCell(const char* text) : value_(text) {}
    virtual ~TextCell() {}
    virtual unsigned type() const { return 34; }
    virtual IObjectContainer* clone() const { return new TextCell(value_.data()); }
private:
    BasicString<char> value_;
};

// a cell for other letters; 37 is the framework's type of BasicString<unsigned short>
class WideCell : public Variant::IObjectContainer {
public:
    explicit WideCell(const unsigned short* text) : value_(text) {}
    virtual ~WideCell() {}
    virtual unsigned type() const { return 37; }
    virtual IObjectContainer* clone() const { return new WideCell(value_.data()); }
private:
    BasicString<unsigned short> value_;
};

// one column: the framework's own map from row to cell, which it fills and frees
template<class Key, class Value> class Map {
public:
    Map() : buckets_(0), modulus_(17), size_(0), unused_(0), pool_(0), chunk_(10) {}
private:
    void* buckets_;
    unsigned modulus_, size_, unused_;
    void* pool_;
    unsigned chunk_;
};

class DataTableBase {
public:
    DataTableBase(Map<unsigned, Variant>* columns, unsigned count);
    // makes the cell when it is missing
    Variant& at(unsigned row, unsigned column) const;
    void clear();
private:
    Map<unsigned, Variant>* columns_;
    unsigned count_;
};

template<int Columns> class DataTable : public DataTableBase {
public:
    DataTable() : DataTableBase(columns_, Columns) {}
    ~DataTable() { clear(); }
    // text in UTF-8
    void put(unsigned row, unsigned column, const char* text) {
        Variant& cell = at(row, column);
        delete cell.impl;
        cell.impl = 0;
        if (page_runtime::ascii(text)) cell.impl = new TextCell(text);
        else cell.impl = new WideCell(page_runtime::Wide<1024>(text).text);
    }
private:
    Map<unsigned, Variant> columns_[Columns];
};
}
#endif
