//
//  Schema.cpp
//  PA3
//
//  Created by rick gessner on 3/2/23.
//

#include "database/Schema.hpp"
#include <set>
#include <algorithm>
namespace ECE141 {

 //STUDENT: Implement this class...

  Schema::Schema(const std::string aName) : name(aName) {}

  Schema::Schema(const Schema &aCopy) {
    name=aCopy.name;
    attributes = aCopy.attributes;
  }

  Schema::~Schema() {
    //std::cout << "~Schema()\n";
  }

  void Schema::addAttribute(Attribute& anAttribute) {
	  attributes.push_back(anAttribute);
  }

  /*
    | id    | first_name     | last_name      | age   | zipcode|  city  |
    +-------+----------------+----------------+-------+--------+--------+ 
    | 1     | Terry          | Pratchett      | 81    | 20125  | Compton|
  */

  // TODO: insert into row map outside of this function
  StatusResult Schema::newRow(Row &aRow, const std::vector<std::string>& aRowValues, const std::vector<std::string>& aColumns) {
    // Clear aRow
    aRow = Row{}; 
    size_t theColumnsMatched{0}; 
    // First, fill the values provided
	  for (size_t i = 0; i < attributes.size(); ++i) {
		  auto theItr = std::find_if(aColumns.begin(), aColumns.end(),
			  [&](const std::string& aColumnName) {return aColumnName == attributes[i].name;});
		  if (theItr != aColumns.end()) {
        theColumnsMatched++;
        Value theValue;
        StatusResult theResult{stringToValue(attributes[i].type, aRowValues[std::distance(aColumns.begin(), theItr)], theValue)};
        if (!theResult) return theResult; // Error check conversion
			  aRow.set(name, attributes[i].name, theValue);
        if (attributes[i].primary_key) aRow.primary_key = std::get<int>(theValue); 
		  } else { // Did not match a Column
        if (attributes[i].auto_increment) {
			    uint32_t theIncrement{auto_increment_map[attributes[i].name]};
          if (theIncrement == 0) theIncrement = 1; // No more zero index ?
				  aRow.set(name, attributes[i].name, static_cast<int>(theIncrement));
          if (attributes[i].primary_key) aRow.primary_key = static_cast<int>(theIncrement); 
				  auto_increment_map[attributes[i].name] = ++theIncrement;
        } else if (!attributes[i].default_val.empty()) {
          attributes[i].default_val;
          Value theValue;
          StatusResult theResult{stringToValue(attributes[i].type, attributes[i].default_val, theValue)};
          if (!theResult) return theResult; // Error check conversion
			    aRow.set(name, attributes[i].name, theValue); 
			  } else if (!attributes[i].nullable) {
				  return Errors::valueExpected; // Not Nullable
			  } else {
          return Errors::syntaxError; // Error matching column to attribute
        }
      }
	  }
    if (theColumnsMatched != aColumns.size()) return Errors::keyValueMismatch;
    return Errors::noError;
  }

  bool Schema::isValid() {
    bool foundPrimaryKey = false;
    bool foundAutoIncrement = false;
    std::set<std::string> attributeNames;

    for (auto& theAttribute : attributes) {
        // Check if the individual attribute is valid
        if (!theAttribute.isValid()) {
            return false;
        }

        // Ensure attribute names are unique
        if (attributeNames.find(theAttribute.name) != attributeNames.end()) {
            return false;
        }
        attributeNames.insert(theAttribute.name);

        // Ensure only one primary key
        if (theAttribute.primary_key) {
            if (foundPrimaryKey) {
                return false;
            }
            foundPrimaryKey = true;
        }

        // Ensure only one auto_increment field
        if (theAttribute.auto_increment) {
            if (foundAutoIncrement) {
                return false;
            }
            foundAutoIncrement = true;
        }
    }

    return true;
  }
 

}
