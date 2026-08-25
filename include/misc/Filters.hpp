//
//  Filters.hpp
//  RGAssignment5
//
//  Created by rick gessner on 4/4/21.
//  Copyright © 2021 rick gessner. All rights reserved.
//

#ifndef Filters_h
#define Filters_h

#include <stdio.h>
#include <vector>
#include <memory>
#include <string>
#include <variant>
#include "database/Schema.hpp"
#include "tokenizer/Tokenizer.hpp"
#include "database/Row.hpp"

namespace ECE141 {
  
  struct Schema;
  using KeyValues = std::map<std::string, Value>;

  struct DataProvider {
    DataProvider() {}

    DataProvider(std::string& aData, TokenType aType, std::optional<std::string> aTableName = std::nullopt)
        : ttype(aType), data(aData), tableName(aTableName) {}

    DataProvider(const DataProvider& aProvider) {
      *this = aProvider;
    }

    DataProvider& operator=(const DataProvider& aRHS) {
      ttype = aRHS.ttype;
      data = aRHS.data;
      tableName = aRHS.tableName;
      return *this; 
    }

    TokenType                  ttype; // is it a field, or const (#, string)... 
    std::string                data;  // Attribute Name OR Column  
    std::optional<std::string> tableName;

	  // Should get the data, possibly using the currently open database object, and return a value
    StatusResult getValue(const Row& aRow, Value& aValueToGet) const {
      // Case where no table name but is an attribute
      if (tableName) {
        aValueToGet = aRow.getValue(tableName.value(), data);
        return Errors::noError;
      } 

      // Check if it is an attribute 
	    auto theRange = aRow.getData().equal_range(data);
	    auto theCount = std::distance(theRange.first, theRange.second);
      if (theCount > 1) {
        return Errors::ambiguousAttribute;
      } else if (theCount == 1) { 
        aValueToGet = aRow.getValue(data);
        return Errors::noError;
      }

      switch (ttype) {
        case TokenType::number: {
          // TODO: Right now assume all numbers are ints, can't handle timestamp, booleans, or floats
          return stringToValue(DataTypes::int_type, data, aValueToGet); 
          return Errors::noError;
        }
        case TokenType::string: {
          aValueToGet = data;
          return Errors::noError;
        }
        case TokenType::identifier: {
          aValueToGet = data;
          return Errors::noError;
        }
      }
      return Errors::unknownType;
    }

    StatusResult getValue(const Row& aRow, const std::string& aFromTableName, const Row& aJoinRow, const std::string& aJoinTableName, Value& aValueToGet) const {
      if (tableName) {
        if (tableName.value() == aJoinTableName) { 
          if (aJoinRow.getData().find(data) == aJoinRow.getData().end()) return Errors::unknownAttribute;
          aValueToGet = aJoinRow.getValue(aJoinTableName, data); 
          return Errors::noError; 
        } else if (tableName.value() == aFromTableName) {
          if (aRow.getData().find(data) == aRow.getData().end()) return Errors::unknownAttribute;
          aValueToGet = aRow.getValue(aFromTableName, data);
          return Errors::noError; 
        } else {
          return Errors::unknownTable;
        }
      }
      // Case where no table name but is an attribute
      // TODO: No test for ambiguous case, will just return From Table first
      if (aRow.getData().find(data) != aRow.getData().end()) {
        aValueToGet = aRow.getValue(aFromTableName, data);
        return Errors::noError;
      } else if (aJoinRow.getData().find(data) != aJoinRow.getData().end()) {
        aValueToGet = aJoinRow.getValue(data);
        return Errors::noError;
      }
      switch (ttype) {
        case TokenType::number: {
          // TODO: Right now assume all numbers are ints, can't handle timestamp, booleans, or floats
          return stringToValue(DataTypes::int_type, data, aValueToGet); 
          return Errors::noError;
        }
        case TokenType::string: {
          aValueToGet = data;
          return Errors::noError;
        }
        case TokenType::identifier: {
          aValueToGet = data;
          return Errors::noError;
        }
      }
      return Errors::unknownType;
    }
  };

  //---------------------------------------------------
               
  struct Expression {
    using Operand = std::variant<DataProvider, std::shared_ptr<Expression>>;

    // Optional LHS can handle this case:
    // WHERE NOT (NOT age = 3 AND zip > 20000) OR (id = 3 AND first_name = 'John')

    std::optional<Operand> lhs;  //id
    Operand                rhs;  //usually a constant; maybe a field...
    Operators              op;   //=     //users.id=books.author_id
    
    Expression(const Operand &aLHSOperand={},
               const Operators anOp=Operators::unknown_op,
               const Operand &aRHSOperand={})
      : lhs(aLHSOperand), rhs(aRHSOperand),
        op(anOp) {}
    
    Expression(const Expression &anExpr) :
      lhs(anExpr.lhs), rhs(anExpr.rhs),
      op(anExpr.op) {}

    Expression& operator=(const Expression &anExpr) {
      if (this != &anExpr) {
        lhs = anExpr.lhs;
        rhs = anExpr.rhs;
        op = anExpr.op;
      }
      return *this;
    }
  };
  
  using Expressions = std::vector<Expression>;

  //---------------------------------------------------

  class Filters {
  public:
    
      Filters() {};
      Filters(const Filters& aFilters) {};
      ~Filters() {};
    
    size_t        getCount() const {return expressions.size();}
    bool          matches(KeyValues &aList) const;
    Filters&      add(Expression& anExpression);
    Expressions&  getExpressions() {return expressions;}    
    StatusResult  parse(Tokenizer &aTokenizer, Schema &aSchema);
    
  protected:
    Expressions   expressions;
  };
 
}

#endif /* Filters_h */
