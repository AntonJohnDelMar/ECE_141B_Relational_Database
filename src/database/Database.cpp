//
//  Database.cpp
//  PA2
//
//  Created by rick gessner on 2/27/23.
//

#include <map>
#include <algorithm> 
#include "database/Database.hpp"
#include "database/Row.hpp"
#include "misc/Logger.hpp" 

namespace ECE141 {
  
  // Helper function - Refactor somewhere else later // TODO
	

  Database::Database(const std::string aName, AccessMode aMode)
      : storage{aName, aMode}, name(aName), changed(false) {
    //std::string thePath = Config::getDBPath(name);
    //create for read/write
  }

 
  Database::~Database() {
    if(changed) {
      //stuff to save?
    }
  }
  

  static bool evaluateExpression(const Expression& anExpression, const Row& aRow, StatusResult& theResult) {
    if (anExpression.op == Operators::not_op) {
      if (!anExpression.lhs.has_value()) { // For NOT, RHS should contain the expression to negate
        bool theRHSValue = evaluateExpression(*std::get<std::shared_ptr<Expression>>(anExpression.rhs), aRow, theResult);
        return !theRHSValue;
      } else {
        theResult = Errors::statementExpected;
        return false;
      }
    } else if (std::holds_alternative<std::shared_ptr<Expression>>(anExpression.lhs.value())) {
      bool theLHSValue = evaluateExpression(*std::get<std::shared_ptr<Expression>>(anExpression.lhs.value()), aRow, theResult);
      bool theRHSValue = evaluateExpression(*std::get<std::shared_ptr<Expression>>(anExpression.rhs), aRow, theResult);
      switch (anExpression.op) {
      case Operators::and_op:
        return theLHSValue && theRHSValue;
      case Operators::or_op:
        return theLHSValue || theRHSValue;
      default:
        theResult = Errors::unsupportedLogicalOperator;
        return false;
      }
    } else {
      if (anExpression.lhs.has_value()) {
        Value theLHSValue{0};
        Value theRHSValue{0};
        if (anExpression.lhs.has_value() && std::holds_alternative<DataProvider>(anExpression.lhs.value())) {
          //std::string columnName = std::get<DataProvider>(anExpression.lhs.value()).data;
          if (!std::get<DataProvider>(anExpression.lhs.value()).getValue(aRow, theLHSValue)) {theResult = Errors::invalidExpression; return false;}
        }
        if (std::holds_alternative<DataProvider>(anExpression.rhs)) {
          if (!std::get<DataProvider>(anExpression.rhs).getValue(aRow, theRHSValue)) {theResult = Errors::invalidExpression; return false;}
        }
        switch (anExpression.op) {
        case Operators::equal_op:    return equals(theLHSValue, theRHSValue);
        case Operators::notequal_op: return !(equals(theLHSValue, theRHSValue));
        case Operators::lt_op:       return lessThan(theLHSValue, theRHSValue);
        case Operators::gt_op:       return greaterThan(theLHSValue, theRHSValue);
        case Operators::lte_op:      return !greaterThan(theLHSValue, theRHSValue);
        case Operators::gte_op:      return !lessThan(theLHSValue, theRHSValue);
        default: theResult = Errors::syntaxError; return false;
        }
      } else theResult = Errors::syntaxError; return false; 
    }
  }

    static bool evaluateJoinExpression(const std::string& aFromTableName, const std::string& aJoinTableName, const Expression& anExpression, const Row& aRow, const Row& aJoinRow, StatusResult& theResult) {
    if (anExpression.op == Operators::not_op) {
      if (!anExpression.lhs.has_value()) { // For NOT, RHS should contain the expression to negate
        bool theRHSValue = evaluateJoinExpression(aFromTableName, aJoinTableName, *std::get<std::shared_ptr<Expression>>(anExpression.rhs), aRow, aJoinRow, theResult);
        return !theRHSValue;
      } else {
        theResult = Errors::statementExpected;
        return false;
      }
    } else if (std::holds_alternative<std::shared_ptr<Expression>>(anExpression.lhs.value())) {
      bool theLHSValue = evaluateJoinExpression(aFromTableName, aJoinTableName,*std::get<std::shared_ptr<Expression>>(anExpression.lhs.value()), aRow, aJoinRow, theResult);
      bool theRHSValue = evaluateJoinExpression(aFromTableName, aJoinTableName, *std::get<std::shared_ptr<Expression>>(anExpression.rhs), aRow, aJoinRow, theResult);
      switch (anExpression.op) {
      case Operators::and_op:
        return theLHSValue && theRHSValue;
      case Operators::or_op:
        return theLHSValue || theRHSValue;
      default:
        theResult = Errors::unsupportedLogicalOperator;
        return false;
      }
    } else {
      if (anExpression.lhs.has_value()) {
        Value theLHSValue{0};
        Value theRHSValue{0};
        if (anExpression.lhs.has_value() && std::holds_alternative<DataProvider>(anExpression.lhs.value())) {
          //std::string columnName = std::get<DataProvider>(anExpression.lhs.value()).data;
          if (!std::get<DataProvider>(anExpression.lhs.value()).getValue(aRow, aFromTableName, aJoinRow, aJoinTableName, theLHSValue)) {theResult = Errors::invalidExpression; return false;}
        }
        if (std::holds_alternative<DataProvider>(anExpression.rhs)) {
          if (!std::get<DataProvider>(anExpression.rhs).getValue(aRow, aFromTableName, aJoinRow, aJoinTableName, theRHSValue)) {theResult = Errors::invalidExpression; return false;}
        }
        switch (anExpression.op) {
        case Operators::equal_op:    return equals(theLHSValue, theRHSValue);
        case Operators::notequal_op: return !(equals(theLHSValue, theRHSValue));
        case Operators::lt_op:       return lessThan(theLHSValue, theRHSValue);
        case Operators::gt_op:       return greaterThan(theLHSValue, theRHSValue);
        case Operators::lte_op:      return !greaterThan(theLHSValue, theRHSValue);
        case Operators::gte_op:      return !lessThan(theLHSValue, theRHSValue);
        default: theResult = Errors::syntaxError; return false;
        }
      } else theResult = Errors::syntaxError; return false; 
    }
  }

    
    StatusResult Database::select(View& aView, const std::string& aTableName, DBQuery& aDBQuery) {
      Logger::getInstance().log(LogLevel::Trace, "SELECT: Finished Parsing\n");
      StatusResult theResult{ Errors::noError };
      auto theTable = storage.tableMap.find(aTableName);
      if (theTable == storage.tableMap.end()) {
          return Errors::unknownTable;
      }
      uint32_t theTablePos{ theTable->second };
      uint32_t theSchemaPos;
      Block theBlock;
      Schema theSchema;
      std::map<uint32_t, uint32_t> theRowMap;
      storage.loadTable(theRowMap, theSchemaPos, theTablePos);
      storage.readBlock(theSchemaPos, theBlock);
      storage.loadSchema(theSchema, theBlock);
	    theSchema.name = aTableName; 
    
      // Loop over each Block in From Table
      Block theRowBlock;
      std::vector<Row> theRowVector;
      size_t theRowCount{0};
      std::vector<std::map<uint32_t, bool>> theJoinMatches(aDBQuery.join.size());
      for (const auto& [thePrimaryKey, thePos] : theRowMap) {
        // Load Row
        Row theRow;
        storage.readBlock(thePos, theRowBlock);
        if (!storage.loadRow(theRow, theSchema, theRowBlock)) return Errors::unknownIndex;
        theRow.primary_key = thePrimaryKey;
	      std::vector<Row> theProjection;
        theProjection.push_back(theRow); 

        // JOIN: Joining logic
        size_t theJoinNumber{0};
        for (auto& theJoin : aDBQuery.join) { // Multiple joins For Loop START
          // JOIN: Open Join Table
          uint32_t theJoinTablePos;
          uint32_t theJoinSchemaPos;
          std::map<uint32_t, uint32_t> theJoinRowMap;
          Schema theJoinSchema;
          auto theJoinTable{storage.tableMap.find(theJoin.tableName)};
          if (theJoinTable == storage.tableMap.end()) {
            return Errors::unknownTable;
          }
          theJoinTablePos = theJoinTable->second;
          storage.loadTable(theJoinRowMap, theJoinSchemaPos, theJoinTablePos);
          storage.readBlock(theJoinSchemaPos, theBlock);
          storage.loadSchema(theJoinSchema, theBlock);
          theJoinSchema.name = theJoin.tableName;

          bool theFromMatches{false};
          size_t theJoinCount{0}; 
          std::vector<Row> theProjectionForNextJoin;
          //Loading each join row
		      for (const auto& [thePrimaryKey, thePos] : theJoinRowMap) { 
			      Row theJoinRow;
			      storage.readBlock(thePos, theRowBlock);
			      if (!storage.loadRow(theJoinRow, theJoinSchema, theRowBlock)) return Errors::unknownIndex;
			      theJoinRow.primary_key = thePrimaryKey;
            for (Row theProjectionRow : theProjection) {
              bool theJoinMatched{evaluateJoinExpression(aTableName, theJoin.tableName, theJoin.on, theProjectionRow, theJoinRow, theResult)};
              //theJoinMatches[thePrimaryKey] = theJoinMatches[thePrimaryKey] ? true : theJoinMatched;
              if (!theJoinMatches[theJoinNumber][thePrimaryKey]) {
                theJoinMatches[theJoinNumber][thePrimaryKey] = theJoinMatched;
              }
              if (!theResult) return theResult;
              const auto& theJoinData{theJoinRow.getData()};
              if (theRowCount == 0) { // First Row, setup JoinRowMap(s)
                for (const auto& [thePrimaryKey, thePos] : theJoinRowMap) {
                  theJoinMatches[theJoinNumber].insert({thePrimaryKey, false});
                }
              }
              switch (theJoin.type) {
              case PhraseType::left_join_type: {
                if (theJoinMatched) {
                  // Expression Matched, Join the Rows together
                  theFromMatches = true;
                  theProjectionRow.copyAttributes(theJoinRow, theJoin.tableName);
                  theProjectionForNextJoin.push_back(theProjectionRow);
                } else {
                  // all left fields should be kept even if false, set join fields to NULL
                  if (!theFromMatches && theJoinCount == theJoinRowMap.size() - 1) { // If No matches and is Final Row in Join Table
                    theProjectionRow.nullAttributes(theJoinRow, theJoin.tableName);
                    theProjectionForNextJoin.push_back(theProjectionRow);
                  }
                }
                break;
              }
              case PhraseType::right_join_type: {
                Row theTempProjectionRow{ theProjectionRow };
                if (theJoinMatched) {
                  // Expression Matched, Join the Rows together
                  theProjectionRow.copyAttributes(theJoinRow, theJoin.tableName);
                  theProjectionForNextJoin.push_back(theProjectionRow);
                }
                // Right Join Null Values
                if (theJoinCount == theJoinRowMap.size() - 1 && theRowCount == theRowMap.size() - 1) { // If is Final Row in both tables
                  for (const auto& [thePrimaryKey, thereWasAMatch] : theJoinMatches[theJoinNumber]) {
                    if (!thereWasAMatch) {
                      storage.readBlock(thePos, theRowBlock);
                      if (!storage.loadRow(theJoinRow, theJoinSchema, theRowBlock)) return Errors::unknownIndex;
                      theJoinRow.nullAttributes(theTempProjectionRow, aTableName);
                      theProjectionForNextJoin.push_back(theJoinRow);
                    }
                  }
                }
                break;
              }
              case PhraseType::inner_join_type: {
                if (theJoinMatched) {
                  // Expression Matched, Join the Rows together
                  theProjectionRow.copyAttributes(theJoinRow, theJoin.tableName);
                  theProjectionForNextJoin.push_back(theProjectionRow);
                }
                break;
              }
              case PhraseType::full_join_type: {
                Row theTempProjectionRow{ theProjectionRow };
                if (theJoinMatched) {
                  // Expression Matched, Join the Rows together
                  theFromMatches = true;
                  theProjectionRow.copyAttributes(theJoinRow, theJoin.tableName);
                  theProjectionForNextJoin.push_back(theProjectionRow);
                }
                else {
                  // all left fields should be kept even if false, set join fields to NULL
                  if (!theFromMatches && theJoinCount == theJoinRowMap.size() - 1) { // If No matches and is Final Row in Join Table
                    theProjectionRow.nullAttributes(theJoinRow, theJoin.tableName);
                    theProjectionForNextJoin.push_back(theProjectionRow);
                  }
                }
                // Right Join Null Values
                if (theJoinCount == theJoinRowMap.size() - 1 && theRowCount == theRowMap.size() - 1) { // If is Final Row in both tables
                  for (const auto& [thePrimaryKey, thereWasAMatch] : theJoinMatches[theJoinNumber]) {
                    if (!thereWasAMatch) {
                      storage.readBlock(thePos, theRowBlock);
                      if (!storage.loadRow(theJoinRow, theJoinSchema, theRowBlock)) return Errors::unknownIndex;
                      theJoinRow.nullAttributes(theTempProjectionRow, aTableName);
                      theProjectionForNextJoin.push_back(theJoinRow);
                    }
                  }
                }
                break;
              }
              case PhraseType::cross_join_type: {
                theProjectionRow.copyAttributes(theJoinRow, theJoin.tableName);
                theProjectionForNextJoin.push_back(theProjectionRow);
                break;
              }
            }
              theJoinCount++;
            }
          }
          theJoinNumber++;
          theProjection = theProjectionForNextJoin;
        }
	      // WHERE: Filtering logic
        // std::vector<size_t> 
	      for (auto& theProjectedRow : theProjection) {
		      if (!aDBQuery.where.has_value() || evaluateExpression(aDBQuery.where.value(), theProjectedRow, theResult)) {
			      if (!theResult) return theResult;
			      theRowVector.push_back(theProjectedRow);
		      }
	      }
        theRowCount++;
      }

      // Exit early if no columns
      if (theRowVector.size() == 0) {
        aView << "Empty Set (0 Rows)\n";  
        return Errors::noError;
      }

      // ORDER BY: Sorting Logic
      Logger::getInstance().log(LogLevel::Trace, "SELECT: Order By\n");
      if (aDBQuery.orderby.has_value()) {
        //if (std::find(theCompleteColumns.begin(), theCompleteColumns.end(), aDBQuery.orderby.value().field) == theCompleteColumns.end()) return Errors::invalidAttribute; // DEBUG: No longer a
        Value theLHSValue, theRHSValue;
        if (!aDBQuery.orderby.value().descending) {
          std::sort(theRowVector.begin(), theRowVector.end(), [&aDBQuery, &theRHSValue, &theLHSValue](const Row& aLHS, const Row& aRHS) {
              aDBQuery.orderby.value().field.getValue(aRHS, theRHSValue);
              aDBQuery.orderby.value().field.getValue(aLHS, theLHSValue);
              return greaterThan(theRHSValue, theLHSValue);
          });
        } else {
          std::sort(theRowVector.begin(), theRowVector.end(), [&aDBQuery, &theLHSValue, &theRHSValue](const Row& aLHS, const Row& aRHS) { 
              aDBQuery.orderby.value().field.getValue(aRHS, theRHSValue);
              aDBQuery.orderby.value().field.getValue(aLHS, theLHSValue);
              return lessThan(theRHSValue, theLHSValue);
          });
        }
      }
    
      //////////////////// Render Projection ///////////////////////////////////
      Logger::getInstance().log(LogLevel::Trace, "SELECT: Render Projection\n");
      // Assumes Row Vector has at least 1 row!
	    std::vector<DataProvider> theSelectedColumns; 
	    if (aDBQuery.selected.all()) {
        for (const auto& [theKey, theTableField] : theRowVector[0].getData()) { 
          std::string theKeyKey(theKey); // structured bindings are stupid
          theSelectedColumns.push_back(DataProvider{theKeyKey, TokenType::identifier, theTableField.tableName});
        }
	    } else {
        theSelectedColumns = aDBQuery.selected.columns;
      }

      // Get Max Size
      std::vector<size_t> theMaxSizes(theSelectedColumns.size(), 0); 
      for (const auto& theRow : theRowVector) {
        for (const auto& [theKey, theTableField] : theRow.getData()) {
          size_t thePos{0};
          for (const auto& theSelectedColumn : theSelectedColumns) {
            Value theValue;
            theResult = theSelectedColumn.getValue(theRow, theValue);
            if (!theResult) return theResult; // Checks Ambiguous Case
            size_t theLength = valueToString(theValue).length(); 
            theMaxSizes[thePos] = std::max(theMaxSizes[thePos], theLength);
            thePos++;
          }
        }
      }
      // Max Size Headers
      size_t thePos{0};
      for (const auto& theSelectedColumn : theSelectedColumns) {
        if (theSelectedColumn.data.length() > theMaxSizes[thePos]) theMaxSizes[thePos] = theSelectedColumn.data.length();
        thePos++;
      } 

      // below generates -> +-------+----------------+----------------+-------+--------+
      //                    | id    | first_name     | last_name      | age   | zipcode| 
      //                    +-------+----------------+----------------+-------+--------+

      drawBorder(theMaxSizes, aView);
      printRowHeaders(theMaxSizes, theSelectedColumns, aView);
      drawBorder(theMaxSizes, aView);

      // below generates -> +-------+----------------+----------------+-------+--------+
      //                    | 1     | Terry          | Pratchett      | 81    | 20125  |
      //                    +-------+----------------+----------------+-------+--------+
      //                    | 2     | Ian            | Tregellis      | 58    | 83311  |
      //
      // 

      size_t i{0};
      for (const auto& theRow : theRowVector) {
        if (aDBQuery.limit.has_value() && i >= aDBQuery.limit) break;
        printRow(theMaxSizes, theSelectedColumns, theRow, aView);
        drawBorder(theMaxSizes, aView);
        i++;
      }

      aView << i << " rows in set ";
      return theResult;
    }

  StatusResult Database::updateRow(View& aView, const std::string& aTableName, DBQuery& aDBQuery) {
    if (!aDBQuery.set.has_value()) return Errors::noError; // Escape if no values to set
	  StatusResult theResult{Errors::noError};
	  auto theTable = storage.tableMap.find(aTableName);
	  if (theTable == storage.tableMap.end()) {
		  return Errors::unknownTable;
	  }
	  uint32_t theTablePos{theTable->second };
	  uint32_t theSchemaPos;
	  Block theBlock;
	  Schema theSchema;
	  std::map<uint32_t, uint32_t> theRowMap;
	  storage.loadTable(theRowMap, theSchemaPos, theTablePos);
	  storage.readBlock(theSchemaPos, theBlock);
	  storage.loadSchema(theSchema, theBlock);

	  std::vector<std::string> theCompleteColumns;    // Potentially refactor into Schema
	  for (auto& attribute : theSchema.attributes) {  // *
		  theCompleteColumns.push_back(attribute.name); // *
	  }                                               // *~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    std::vector<Row> theRowVector;
    Block theRowBlock;
    for (const auto& [thePrimaryKey, thePos] : theRowMap) {
	    Row theRow;
	    storage.readBlock(thePos, theRowBlock);
	    if (!storage.loadRow(theRow, theSchema, theRowBlock)) return Errors::unknownIndex;

	    // Filtering logic
	    theResult;
	    if (!aDBQuery.where.has_value() || evaluateExpression(aDBQuery.where.value(), theRow, theResult)) {
		    if (!theResult) return theResult;
        theRow.primary_key = thePrimaryKey;
		    theRowVector.push_back(theRow);
	    } 
    }

    // TODO: Lots of validation issues
    for (auto theRow : theRowVector) {
      const auto& theRowColumns = theRow.getData();
      for(const auto& [theColumn, theValueToSet] : aDBQuery.set.value()) { // Inefficient, should be running only once, as if 1 row matches, all rows in schema will also match
        if (theRowColumns.find(theColumn) != theRowColumns.end()) {
          Value theValue;
          if (!theValueToSet.getValue(theRow, theValue)) return Errors::invalidAttribute;
          theRow.update(theSchema.name, theColumn, theValue);
        } else {
          return Errors::unknownAttribute;
        }
      }
      size_t theTemp{theRowMap.at(theRow.primary_key)}; // In case Primary Key changed
      Block theBlock;
			storage.saveRow(theRow, theSchema, theBlock);
			storage.writeBlock(theTemp, theBlock);
    }

    storage.saveSchema(theSchema, theBlock);
    storage.writeBlock(theSchemaPos, theBlock);
    storage.saveTable(theRowMap, theSchemaPos, theTablePos);

    aView << "Query Ok. " << std::to_string(theRowVector.size()) << " rows affected. ";

    return StatusResult{Errors::noError};
  };

  StatusResult Database::deleteRow(View& aView, const std::string& aTableName, DBQuery& aDBQuery) {
	  StatusResult theResult{Errors::noError};
	  auto theTable = storage.tableMap.find(aTableName);
	  if (theTable == storage.tableMap.end()) {
		  return Errors::unknownTable;
	  }
	  uint32_t theTablePos{theTable->second };
	  uint32_t theSchemaPos;
	  Block theBlock;
	  Schema theSchema;
	  std::map<uint32_t, uint32_t> theRowMap;
	  storage.loadTable(theRowMap, theSchemaPos, theTablePos);
	  storage.readBlock(theSchemaPos, theBlock);
	  storage.loadSchema(theSchema, theBlock);

	  std::vector<std::string> theCompleteColumns;    // Potentially refactor into Schema
	  for (auto& attribute : theSchema.attributes) {  // *
		  theCompleteColumns.push_back(attribute.name); // *
	  }                                               // *~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    std::vector<Row> theRowVector;
    Block theRowBlock;
    for (const auto& [thePrimaryKey, thePos] : theRowMap) {
	    Row theRow;
	    storage.readBlock(thePos, theRowBlock);
	    if (!storage.loadRow(theRow, theSchema, theRowBlock)) return Errors::unknownIndex;

	    // Filtering logic
	    theResult;
	    if (!aDBQuery.where.has_value() || evaluateExpression(aDBQuery.where.value(), theRow, theResult)) {
		    if (!theResult) return theResult;
        theRow.primary_key = thePrimaryKey;
		    theRowVector.push_back(theRow);
	    } 
    }

    for (auto theRow : theRowVector) {
	  storage.freeBlock(theRowMap[theRow.primary_key]);
      theRowMap.erase(theRow.primary_key);
    }

    storage.saveSchema(theSchema, theBlock);
    storage.writeBlock(theSchemaPos, theBlock);
    storage.saveTable(theRowMap, theSchemaPos, theTablePos);
    
    aView <<"Query Ok. " << std::to_string(theRowVector.size()) << " rows affected. ";

    return StatusResult{Errors::noError};
  };

  // USE: Dump command for debug purposes...
  StatusResult Database::dump(View& aView) {
    TabularView theTableView;
    theTableView.dump(aView, storage);
    return Errors::noError;
  }


  StatusResult Database::createTable(View& aView, const std::string& aTableName, const Schema& aSchema) {
    Block theBlock;
    std::vector<int> theFreePositions;
    storage.getFreeBlocks(2, theFreePositions);
    uint32_t theTablePos(theFreePositions[0]);
    uint32_t theSchemaPos(theFreePositions[1]);

    storage.tableMap.insert({aTableName, theTablePos});

    storage.saveTable(std::map<uint32_t, uint32_t>{}, theSchemaPos, theTablePos);
    storage.saveSchema(aSchema, theBlock);
    storage.writeBlock(theSchemaPos, theBlock);
    aView << "Query OK, 1 row affected ";
	  return Errors::noError;
  }

  StatusResult Database::dropTable(View& aView, const std::string& aTableName) {
	  StatusResult theResult{Errors::noError};
      // ~~~~~[ Must do the following in order: ]~~~~~~
      // Each row block in table row map must be truncated and have header set to free
		  // Schema block must be deleted 
	    // Table block must be deleted
      // Table Name key must be removed from table map

      // Need to link tables together!!! 
      auto theTable = storage.tableMap.find(aTableName);
      if (theTable == storage.tableMap.end()) {
		    return Errors::unknownTable;
      }
	    uint32_t theTablePos{theTable->second};
      storage.tableMap.erase(theTable);
	    uint32_t theSchemaPos;
	    Block theBlock;
	    Schema theSchema;
	    std::map<uint32_t, uint32_t> theRowMap;

		  storage.loadTable(theRowMap, theSchemaPos, theTablePos);
	    storage.readBlock(theSchemaPos, theBlock);
		  storage.freeBlock(theTablePos);
		  storage.freeBlock(theSchemaPos);
      // for (const auto& [theRowPos])
		  // Force Storage to save tablemap
          
          int i{0};
          for (const auto& [theRowPos, theBlockIndex] : theRowMap) {
              storage.freeBlock(theBlockIndex);
              i++;
          }
          

		  Block theTOC{BlockType::table_map_block };
		  storage.saveTableMap(theTOC);
		  storage.writeBlock(0, theTOC);
      
      // Testing if autograder is fixed
      // In the future must free each block in rowvector!!!   TODO!!!
     
      aView << "Query OK, " << i << " rows affected ";
      return theResult;
  }

  StatusResult Database::insertInto(const std::string& aTableName, const std::vector<std::string>& aCols, const std::vector<std::vector<std::string>>& aRows, View& aView) {
	  StatusResult theResult{Errors::noError };
	  auto theTable = storage.tableMap.find(aTableName);
	  if (theTable == storage.tableMap.end()) {
		  return Errors::unknownTable;
	  }
	  uint32_t theTablePos{theTable->second};
	  uint32_t theSchemaPos;
	  Block theBlock;
	  Schema theSchema;
	  std::map<uint32_t, uint32_t> theRowMap;
	  storage.loadTable(theRowMap, theSchemaPos, theTablePos);
	  storage.readBlock(theSchemaPos, theBlock);
	  storage.loadSchema(theSchema, theBlock);


    // If for loop is successful write rows into stream 
	  std::vector<int> theFreePositions;
	  storage.getFreeBlocks(static_cast<uint32_t>(aRows.size()), theFreePositions);
    for(size_t i = 0; i < aRows.size(); i++) {
      Block theRowBlock;
      Row theRow;
      if (!theSchema.newRow(theRow, aRows[i], aCols)) return Errors::cantCreateIndex;
      storage.saveRow(theRow, theSchema, theRowBlock);
      storage.writeBlock(theFreePositions[i], theRowBlock);
      theRowMap.insert({theRow.primary_key, theFreePositions[i]});
    }

	storage.saveSchema(theSchema, theBlock);
    storage.writeBlock(theSchemaPos, theBlock);
    storage.saveTable(theRowMap, theSchemaPos, theTablePos);

	aView << "Query OK, " << aRows.size() << " rows affected ";
    return StatusResult{Errors::noError};
  };

  StatusResult Database::describeTable(View& aView, const std::string& aTableName) {
      StatusResult theResult{ Errors::noError };
      auto theTable = storage.tableMap.find(aTableName);
      if (theTable == storage.tableMap.end()) {
          return Errors::unknownTable;
      }
      uint32_t theTablePos{ theTable->second };
      uint32_t theSchemaPos;
      Block theBlock;
      Schema theSchema;
      std::map<uint32_t, uint32_t> theRowMap;
      storage.loadTable(theRowMap, theSchemaPos, theTablePos);
      storage.readBlock(theSchemaPos, theBlock);
      storage.loadSchema(theSchema, theBlock);
      // ----------------------------------------------------------

      TabularView theTableView;
      theTableView.describeTable(aView, aTableName, theSchema);

      return theResult;
  };

  StatusResult Database::showTables(View& aView) { 
      TabularView theTableView;
      theTableView.showTables(aView, name, storage.tableMap);
   
      return Errors::noError;
  };

  StatusResult Database::Backup(View& aView, const std::string& aDBname) {
    // This method assumes we are currently using the database we want to back up
    std::vector<std::string> theClauses; 
    std::string createDBclause = "CREATE DATABASE " + aDBname + ";";
    theClauses.push_back(createDBclause); 

   for (const auto& [tableName, index] : storage.tableMap) { // iterate through all the tables in the database

     auto theTable = storage.tableMap.find(tableName); 
     uint32_t theTablePos{ theTable->second };
     uint32_t theSchemaPos;
     Block theBlock;
     Schema theSchema; 
     std::map<uint32_t, uint32_t> theRowMap;
     storage.loadTable(theRowMap, theSchemaPos, theTablePos); // load the row map
     storage.readBlock(theSchemaPos, theBlock); // get the schema
     storage.loadSchema(theSchema, theBlock);
     theSchema.name = tableName; 

     // we have the necessary info to make the back up 

     std::string createTableClause = "CREATE TABLE " + tableName + "(";

     std::string  name; // Need to add these to the createTableClause
     DataTypes    type; // just check if true or holds value then print it out
     bool         nullable;
     bool         primary_key;
     bool         auto_increment;
     int          field_length;
     std::string  default_val;

     Block theRowBlock;
     std::vector<Row> theRowVector;
     size_t theRowCount{ 0 };
     for (const auto& [thePrimaryKey, thePos] : theRowMap) { // this iterates through all the rows in a table
       // Load Row
       Row theRow;
       storage.readBlock(thePos, theRowBlock);
       if (!storage.loadRow(theRow, theSchema, theRowBlock)) return Errors::unknownIndex;
       theRow.primary_key = thePrimaryKey;
       std::vector<Row> theProjection;
     }

   }


    return Errors::noError;
  }

  

}