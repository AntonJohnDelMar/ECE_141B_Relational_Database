//
//  View.hpp
//  PA1
//
//  Created by rick gessner on 3/30/23.
//  Copyright © 2018-2023 rick gessner. All rights reserved.
//


#ifndef View_h
#define View_h

#include <sstream>
#include <iostream>
#include <functional>
#include <vector>
#include <iomanip>
#include <string>
#include "misc/Filters.hpp" 
#include "misc/Errors.hpp"
#include "misc/Helpers.hpp"
#include "database/Schema.hpp"
#include "database/Row.hpp"
#include "storage/Storage.hpp"
#include "misc/Logger.hpp" 

namespace ECE141 {
  //completely generic view, which you will subclass to show information
  class View {
  public:
    virtual         ~View() {}
    virtual bool    show(std::ostream &aStream)=0;

	template<typename T>
	View& operator>>(T& aValue) {
	  stream >> aValue;
	  return *this;
	}

	template<typename T>
	View& operator<<(const T& aValue) {
	  stream << aValue;
	  return *this;
	}
  protected:
    
	std::stringstream stream;
  };


  static std::string toUpperCase(const std::string& input) {
    std::string output = input;
    for (char& c : output) {
        c = std::toupper(static_cast<unsigned char>(c));  // Use static_cast to avoid issues with negative chars
    }
    return output;
  }

  static void drawBorder(const std::vector<std::size_t>& aMaxSizes, View& aView) {
    for (auto& theSize : aMaxSizes) {
      std::vector<char> buffer(theSize, '-'); 
      aView << "+" << std::string(buffer.begin(), buffer.end()) << "--";
    }
    aView << "+\n";
  };

  static void printRowHeaders(const std::vector<size_t>& theMaxSizes, const std::vector<DataProvider>& aSelectedColumns, View& aView) {
      for (size_t i = 0; i < aSelectedColumns.size(); ++i) {
          aView << "| " << std::left << std::setw(theMaxSizes[i]) << aSelectedColumns[i].data << " ";
      }
      aView << "|\n";
  };

  static void printRow(const std::vector<size_t>& theMaxSizes, const std::vector<DataProvider>& aSelectedColumns, const Row& aRow, View& aView) {
    size_t i{0};
	  for (const auto& theSelectedColumn : aSelectedColumns) {
      Value theValue;
      theSelectedColumn.getValue(aRow, theValue);
		  aView << "| " << std::left << std::setw(theMaxSizes[i++]) << valueToString(theValue) << " ";
	  }
	  aView << "|\n";
  };


  using ViewListener = std::function<void(View &aView)>;

  class PrepopulatedView : public View{
  public:
    bool show(std::ostream& aStream) override {
  	  aStream << stream.str();
	  return true;
    }
  };

  class ErrorView : public View {
  public:
	  void setError(Errors anError) {
		  theError = "Error 101: " + std::string(Helpers::errorToString(anError)) + " at line 1";
	  }
	  bool show(std::ostream& aStream) override {
		  aStream << theError << "\n";
		  return true;
	  }
  protected:
	  std::string theError;
  };

  class TabularView : public View {
  public:
      StatusResult describeTable(View& aView, const std::string& aTableName, Schema aSchema) {
          aView << "+--------------+--------------+------+-----+---------+-----------------------------+\n";
          aView << "| Field        | Type         | Null | Key | Default | Extra                       |\n";
          aView << "+--------------+--------------+------+-----+---------+-----------------------------+\n";

          for (auto theAttribute : aSchema.attributes) {
              std::string dataTypeOutput = Helpers::dataTypeToString(theAttribute.type);
              if (theAttribute.type == DataTypes::varchar_type) {
                  dataTypeOutput += "(" + std::to_string(theAttribute.field_length) + ")";
              }

              std::string extra = "";
              if (theAttribute.auto_increment) extra += "auto_increment ";
              if (theAttribute.primary_key) extra += "primary key ";

              aView << "| " << std::setw(13) << std::left << theAttribute.name
                  << "| " << std::setw(13) << std::left << dataTypeOutput
                  << "| " << std::setw(5) << std::left << Helpers::boolToString(theAttribute.nullable)
                  << "| " << std::setw(4) << std::left << Helpers::boolToStringBlank(theAttribute.primary_key)
                  << "| " << std::setw(8) << std::left << toUpperCase(theAttribute.default_val)
                  << "| " << std::setw(28) << std::left << extra << "|\n";
          };
          aView << "+--------------+--------------+------+-----+---------+-----------------------------+\n";
          aView << aSchema.getAttributeCount() << " rows in set ";
          return Errors::noError;
      };

      StatusResult showTables(View& aView, std::string aDBName, std::map<std::string, uint32_t> aTableMap) {
          aView << "+-------------------------+\n";
          aView << "| Tables_in_" << std::setw(14) << std::left << aDBName << "|\n";
          aView << "+-------------------------+\n";
          for (auto [theName, thePos] : aTableMap) {
              aView << "| " << std::setw(24) << std::left << theName << "|\n";
          }
          aView << "+-------------------------+\n";

          aView << aTableMap.size() << " rows in set ";
          return Errors::noError;
      };

      StatusResult dump(View& aView, Storage& aStorage) {
          using BlockVisitor = std::function<bool(Block&, uint32_t)>;
          aView << "+------+-----------+-----+\n";
          aView << "| #    | Type      | Id  |\n";
          aView << "+------+-----------+-----+\n";
          int theRows{ 0 };
          aStorage.each([&](Block& aBlock, uint32_t aPos) {
              aView << "| " << std::setw(5) << std::left << aPos;
              aView << "| " << std::setw(10) << std::left << static_cast<char>(aBlock.header.type);
              aView << "| " << std::setw(4) << std::left << " " << "|\n";
              if (static_cast<char>(aBlock.header.type) == 'R') theRows++;
              return true;
              });
          aView << "+------+-----------+-----+\n";
          aView << "Query OK, " << theRows << " rows in set ";
          return Errors::noError;
      }

      bool show(std::ostream& aStream) override {
          aStream << stream.str() << "\n";
          return true;
      }
  protected:
      std::stringstream stream;
  };

 

  // Testing show tables
  // ~~~~~~~~~~~~~~~~~~~~~~~~[ View Helper Methods ]~~~~~~~~~~~~~~~~~~~~~~~~~~~~

 
  
};

#endif /* View_h */
