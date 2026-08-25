//
//  Schema.hpp
//  PA3
//
//  Created by rick gessner on 3/18/23.
//  Copyright © 2023 rick gessner. All rights reserved.
//

#ifndef Schema_hpp
#define Schema_hpp

#include <memory>
#include <string>
#include "Attribute.hpp"
#include "misc/Errors.hpp"
#include "database/Row.hpp"
#include <sstream>
#include <ctime>
#include <iomanip>
#include <chrono>
#include "database/Row.hpp" 

namespace ECE141 {
  
  struct Schema {
                       Schema() {};
                       Schema(const std::string aName);
                       Schema(const Schema &aCopy);
                       ~Schema();

    StatusResult       newRow(Row& aRow, const std::vector<std::string>& aRowValues, const std::vector<std::string>& aColumns);
    const std::string& getName() const {return name;}
	  size_t             getAttributeCount() const {return attributes.size();}
    void               addAttribute(Attribute& anAttribute);
	  bool               isValid();


    AttributeList                   attributes; 
    std::string                     name;
    std::map<std::string, uint32_t> auto_increment_map;
  };
  
  
  static inline StatusResult stringToValue(const DataTypes& aDataType, const std::string& aValueToConvert, Value& aValue) {
    // Assume conversion will succeed initially
    switch (aDataType) {
    case DataTypes::int_type:
      try {
        aValue = std::stoi(aValueToConvert);
      } catch (const std::invalid_argument&) {
        return Errors::syntaxError; // Conversion failed
      }
      break;
    case DataTypes::bool_type:
      if(aValueToConvert == "true") { aValue = true; return Errors::noError; }
      if(aValueToConvert == "false") { aValue = false; return Errors::noError; }
      return Errors::syntaxError; // Conversion failed
      break;
    case DataTypes::float_type:
      try {
        aValue = std::stof(aValueToConvert);
      } catch (const std::invalid_argument&) {
        Errors::syntaxError; // Conversion failed
      }
      break;
    case DataTypes::varchar_type:
      aValue = aValueToConvert; 
      break;
    case DataTypes::timestamp_type: {
        std::istringstream iss(aValueToConvert);
        std::tm theTemp = {};
        iss >> std::get_time(&theTemp, "%Y-%m-%d %H:%M:%S"); // TODO: convert to time_t
        //std::cout << "\n [DEBUG] Schema.hpp timestamp to string not done!!!\n"; // DEBUG
        /*if (iss.fail()) {
          return Errors::syntaxError; // Conversion failed
        }*/
        theTemp.tm_isdst = -1;
        std::time_t time = std::mktime(&theTemp);
        aValue = time;
      }
      break;
    default: 
      return Errors::syntaxError; // Unknown data type
      break;
    }
    return Errors::noError; 
  }

  // Define a helper function to convert tm to string
  static inline std::string tmToString(const tm& time) {
    std::ostringstream oss;
    oss << std::put_time(&time, "%Y-%m-%d %H:%M:%S");
    return oss.str();
  }

  static inline std::string valueToString(const Value& aValue) {
    return std::visit([](auto&& arg) -> std::string {
      using T = std::decay_t<decltype(arg)>;
      if constexpr (std::is_same_v<T, bool>) {
        return arg ? "true" : "false";
      }
      else if constexpr (std::is_same_v<T, int> || std::is_same_v<T, float> || std::is_same_v<T, long int>) {
        return std::to_string(arg);
      }
      else if constexpr (std::is_same_v<T, std::string>) {
        return arg;
      }
      else if constexpr (std::is_same_v<T, tm>) {
        return tmToString(arg);
      }
      else {
        return "unknown";
      }
    }, aValue);
  }

}
#endif /* Schema_hpp */