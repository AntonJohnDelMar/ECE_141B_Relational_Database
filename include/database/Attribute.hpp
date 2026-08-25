//
//  Attribute.hpp
//  PA3
//
//  Created by rick gessner on 4/18/22.
//  Copyright © 2023 rick gessner. All rights reserved.
//

#ifndef Attribute_hpp
#define Attribute_hpp

#include <stdio.h>
#include <string>
#include <vector>
#include <optional>
#include <variant>
#include <chrono>
#include "tokenizer/keywords.hpp"
#include "misc/BasicTypes.hpp"

namespace ECE141 {

  struct Attribute {
    Attribute(std::string aName="", DataTypes aType=DataTypes::no_type, int aSize=0,
        std::string aDefault="NULL", bool aNullable=0, bool aPrimaryKey=0, bool anAutoInc=0) :
		          name{aName}, type{aType}, field_length{aSize}, default_val{aDefault},
		          nullable{aNullable}, primary_key{aPrimaryKey}, auto_increment{anAutoInc} {}
    ~Attribute();
    Attribute(const Attribute& aCopy);
    Attribute& operator=(const Attribute& aCopy);
    bool isValid();
    
    std::string  name;
    DataTypes    type; 
    bool         nullable;
    bool         primary_key;
	  bool         auto_increment;
	  int          field_length;
	  std::string  default_val; 
  };
  
  using AttributeList = std::vector<Attribute>;
}
#endif /* Attribute_hpp */
