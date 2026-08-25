//
//  Attribute.hpp
//  PA3
//
//  Created by rick gessner on 4/18/22.
//  Copyright © 2023 rick gessner. All rights reserved.
//

#include "database/Attribute.hpp"

namespace ECE141 {
    Attribute::Attribute(const Attribute& aCopy)
        : name(aCopy.name), type(aCopy.type), nullable(aCopy.nullable),
        primary_key(aCopy.primary_key), auto_increment(aCopy.auto_increment),
        default_val(aCopy.default_val), field_length(aCopy.field_length) {}
  
  Attribute& Attribute::operator=(const Attribute& aCopy) {
		if (this != &aCopy) {
			name = aCopy.name;
			type = aCopy.type;
			nullable = aCopy.nullable;
			primary_key = aCopy.primary_key;
			auto_increment = aCopy.auto_increment;
			default_val = aCopy.default_val;
			field_length = aCopy.field_length;
		}
		return *this;
	}

 
  Attribute::~Attribute() {}
  
  bool Attribute::isValid() {
	  // Check for auto_increment constraints
	  if (auto_increment) {
		  // auto_increment must be used with primary_key and must not be nullable
		  if (!primary_key || nullable) {
			  return false;
		  }
		  // auto_increment should only be on integer types
		  if (type != DataTypes::int_type) {
			  return false;
		  }
	  }

	  // Check primary key constraints
	  if (primary_key && nullable) {
		  // primary_key cannot be nullable
		  return false;
	  }

	  // Check for valid field_length for VARCHAR
	  if (type == DataTypes::varchar_type && field_length == 0) {
		  return false;
	  }

	  // Default values are not typically allowed for certain types
	  /*
	  if (default_val) {
		  // Let's assume defaults aren't allowed for bool, datetime, and float in this simplified model
		  if (type == DataTypes::bool_type || type == DataTypes::datetime_type || type == DataTypes::float_type) {
			  return false;
		  }
	  }
	  */
	  return true;
  }
}
