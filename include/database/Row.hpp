//
//  Row.hpp
//  PA3
//
//  Created by rick gessner on 4/2/23.
//

#ifndef Row_hpp
#define Row_hpp

#include <stdio.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include <memory>
#include <stdexcept>
#include <ctime> 
#include <array>
#include "Attribute.hpp"
#include "misc/BasicTypes.hpp"

namespace ECE141 {

  using Value = std::variant<bool, int, float, std::time_t, std::string>;

  struct TableField {
    std::string tableName;
    Value value;
  };

  class Row { 
  public:
    Row(uint32_t aPrimaryKey=0);
    Row(const Row &aRow);
    ~Row();
    Row& operator=(const Row& aRHS);
    bool operator==(Row &aCopy) const;
    Row& set(const std::string& aTableName, const std::string &aKey, const Value &aValue);
    Row& update(const std::string& aTableName, const std::string &aKey, const Value &aValue);
    Value getValue(const std::string& aKey) const;
    Value getValue(const std::string& aTableName, const std::string& aKey) const;
    Row& copyAttributes(const Row& aRow, const std::string& aTableName);
    Row& nullAttributes(const Row& aRow, const std::string& aTableName);
    std::multimap<const std::string, TableField>& getData();
    const std::multimap<const std::string, TableField>& getData() const;
    
    uint32_t primary_key;
  protected:
    std::multimap<const std::string, TableField> data; 
  };

  /////////// Helper Function //////////////////////////////
  static bool equals (const Value& aLHS, const Value& aRHS) { 
    bool theResult = false;
    std::visit([&] (const auto& aLHS) {
      std::visit([&](const auto& aRHS) {
        if constexpr (std::is_same_v<decltype(aLHS), decltype(aRHS)>) {
          theResult = aLHS == aRHS;
        }
      }, aRHS);
    }, aLHS);
    return theResult;
  }

  static bool greaterThan (const Value& aLHS, const Value& aRHS) { 
    bool theResult = false;
    std::visit([&] (const auto& aLHS) {
      std::visit([&](const auto& aRHS) {
        if constexpr (std::is_same_v<decltype(aLHS), decltype(aRHS)>) {
          theResult = aLHS > aRHS;
        }
      }, aRHS);
    }, aLHS);
    return theResult;
  }

  static bool lessThan(const Value& aLHS, const Value& aRHS) {
	  bool theResult = false;
	  std::visit([&](const auto& aLHS) {
		  std::visit([&](const auto& aRHS) {
			  if constexpr (std::is_same_v<decltype(aLHS), decltype(aRHS)>) {
				  theResult = aLHS < aRHS;
			  }
			  }, aRHS);
		  }, aLHS);
	  return theResult;
  }

  //-------------------------------------------

  //using RowCollection = std::vector<std::unique_ptr<Row>>; 
}
#endif /* Row_hpp */