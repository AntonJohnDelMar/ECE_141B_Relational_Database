//
//  Row.cpp
//  PA3
//
//  Created by rick gessner on 4/2/22.
//

#include <stdio.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include <algorithm>
#include <memory>
#include "database/Row.hpp"

namespace ECE141 {
  
  Row::Row(uint32_t aPrimaryKey) : primary_key{aPrimaryKey} {}

  Row::Row(const Row &aRow) {*this=aRow;}

  Row& Row::operator=(const Row& aRHS) {
    primary_key = aRHS.primary_key;
    data = aRHS.data;
    return *this;
  }

  Row::~Row() {}

  bool Row::operator==(Row &aRHS) const {
    if (primary_key == aRHS.primary_key) return true;
    return false;
  }

  Value Row::getValue(const std::string& aTableName, const std::string& aKey) const {
	  return std::find_if(data.begin(), data.end(), [&aKey, &aTableName](const std::pair<std::string, TableField>& thePair) {
		  return (thePair.first == aKey && thePair.second.tableName == aTableName);
    })->second.value;
  }

  Value Row::getValue(const std::string& aKey) const {
    return data.find(aKey)->second.value;
  }

  std::multimap<const std::string, TableField>& Row::getData() {return data;}

  const std::multimap<const std::string, TableField>& Row::getData() const {return data;}

  Row& Row::set(const std::string& aTableName, const std::string &aKey, const Value &aValue) {
    data.insert({ aKey, TableField{aTableName, aValue} });
    return *this; 
  }

  Row& Row::copyAttributes(const Row& aRow, const std::string& aTableName) {
    for (const auto& [theKey, theTableField] : aRow.data) {
      set(aTableName, theKey, theTableField.value);
    }
    return *this;
  }

  Row& Row::nullAttributes(const Row& aRow, const std::string& aTableName) {
    for (const auto& [theKey, theTableField] : aRow.data) {
      set(aTableName, theKey, std::string{"NULL"});
    }
    return *this;
  }

  Row& Row::update(const std::string& aTableName, const std::string &aKey, const Value &aValue) {
    auto theRange = data.equal_range(aKey);
    data.erase(theRange.first, theRange.second);
    data.insert({aKey, TableField{aTableName, aValue}});
    return *this;
  }
}