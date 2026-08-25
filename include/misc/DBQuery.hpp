//
//  DBQuery.hpp
//  PA5
//
//  Created by rick gessner on 4/7/23.
//

#ifndef DBQuery_h
#define DBQuery_h

#include "database/Schema.hpp"
#include "misc/Filters.hpp"
#include "parser/Phrasalizer.hpp"
#include <optional>

namespace ECE141 {

  using Set = std::optional<std::map<std::string, DataProvider>>;

  struct OrderBy {
    OrderBy(DataProvider aField, bool aDesending=false) : field(aField), descending(aDesending) {}
    DataProvider    field;
    bool            descending; 
  };

 
  struct Selections {
      std::vector<DataProvider> columns;
      bool all() {
          if (columns.size() == 1 && columns[0].data == "*") return true;
          return false;
      } 
  };

  struct Join { 
    Join(const PhraseType& aJoinType=PhraseType::left_join_type) : type{aJoinType} {}
    std::string tableName;
    PhraseType type;
    Expression on;
  };

  struct Count {
    size_t theCount;
    bool hasCount; 
  };

  struct DBQuery { 
    DBQuery() {}
	  Filters  filters;
    std::string fromTableName;
    Selections selected;
    std::optional<int> limit{std::nullopt};
    std::optional<OrderBy> orderby{std::nullopt}; 
    std::optional<Expression> where{std::nullopt};
    Set set{std::nullopt};
    std::vector<Join> join;
    Count theCount; 
    //SELECT *, or a comma separated list of fields
    //where specific options...
    //offset
    //limit
    //group, etc.
    //maybe joins?  

    bool matchesSchema(const Schema& aSchema) const {
      return true;
    }
  };

}

#endif /* DBQuery_h */


