#ifndef Select_hpp
#define Select_hpp

#include "parser/PhraseParser.hpp"
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include "database/Schema.hpp"
#include "database/Attribute.hpp"
#include "misc/DBQuery.hpp"

namespace ECE141 {

	static const PhraseMap JoinTypes {
		{PhraseType::cross_join_type, {Keywords::cross_kw, Keywords::join_kw}},
		{PhraseType::left_join_type, {Keywords::left_kw, Keywords::join_kw}},
		{PhraseType::right_join_type, {Keywords::right_kw, Keywords::join_kw}},
		{PhraseType::inner_join_type, {Keywords::inner_kw, Keywords::join_kw}},
		{PhraseType::full_join_type, {Keywords::full_kw, Keywords::outer_kw, Keywords::join_kw}},
		//{PhraseType::natural_join_type, {Keywords::natural_kw, Keywords::join_kw}},
	};

  struct SelectCommand : public CommandExecutableCRTP<SelectCommand> {

		SelectCommand(AppController& anAppController, Command* aCommand=nullptr) :
                  CommandExecutableCRTP{anAppController, aCommand},
                  theWhereParser{PhraseParser::newPhrase(aCommand)},
                  theOrderParser{PhraseParser::newPhrase(aCommand)},
                  theLimitParser{PhraseParser::newPhrase(aCommand)},
				          theJoinParser{PhraseParser::newPhrase(aCommand)} {

			// TODO: Multiple Joins are setup, but will not parse because parser chain does not allow multiple of the same parser      
			theJoinParser
			.phraseMap(JoinTypes, [&](PhraseType theJoinType) {
				if (theJoinType == PhraseType::cross_join_type) theJoinIsCrossJoin = true;
				theJoin = Join(theJoinType);
			})
			.identifier(joinTableName)
			.callback([&]{
				if (theJoinIsCrossJoin) {
					std::string theTemp{"1"};
					theJoin.on = Expression{DataProvider{theTemp, TokenType::number}, Operators::equal_op, DataProvider{theTemp, TokenType::number}};
          theJoin.tableName = joinTableName;
          dbQuery.join.push_back(theJoin);
          theJoin = Join{};
					theJoinIsCrossJoin = false;
          return Errors::stopIfFlag;
				}
				return Errors::noError;
			})
			.keyword(Keywords::on_kw)
			.expressionParser([&](Expression anExpression) {
				theJoin.on = anExpression;
				theJoin.tableName = joinTableName;
				dbQuery.join.push_back(theJoin);
				theJoin = Join{};
			});

			theWhereParser
			.keyword(Keywords::where_kw) 
		  .expressionParser([&](Expression anExpression) {
				dbQuery.where = anExpression;
		  });
			
			theOrderParser
			.keyword(Keywords::order_kw)
			.keyword(Keywords::by_kw)
			.tableField(theField)
			.optionalPhraseMap({
				{PhraseType::asc_clause,  {Keywords::asc_kw}}, 
				{PhraseType::desc_clause, {Keywords::desc_kw}},
			}, [&](PhraseType aPhraseType) {
				descending = (aPhraseType != PhraseType::asc_clause);
			})
			.callback([&]() {
			  dbQuery.orderby = OrderBy{theField, descending};
				return Errors::noError; 
			});
			
			theLimitParser
			.keyword(Keywords::limit_kw)
			.number(theLimit)
			.callback([&]() {
				dbQuery.limit = std::stoi(theLimit);
				return Errors::noError;
			});
    }
		//////////////////////////////////////////////////////////////////////////////////////////////////////
		//
		// > SELECT * from Users where first_name="Adele";
		// > SELECT first_name, last_name from Users LIMIT 3 order by last_name 
		// > SELECT id, first_name, last_name, zipcode from Users where zipcode>92120 order by zipcode LIMIT 2
		//
		//////////////////////////////////////////////////////////////////////////////////////////////////////

		StatusResult doParse() { 
			std::vector<PhraseParser> thePhraseParsers {
			    theWhereParser, 
			    theOrderParser, 
			    theLimitParser,
			    theJoinParser
			};
			return PhraseParser::newPhrase(command)
            .keyword(Keywords::select_kw)
						.commaSeparatedDataProviders(dbQuery.selected.columns)
             //.commaSeparatedWords(dbQuery.selected.columns)
            .keyword(Keywords::from_kw)
            .identifier(tablename, true)
            .optionalMultiple()
            .parserChain(thePhraseParsers, 2)
            .parse(); // Ends the builder
 		}

		void reset() override {
			dbQuery = DBQuery{};
			theField = DataProvider{}; 
			theWhereParser.setCommand(command); 
			theOrderParser.setCommand(command);
			theLimitParser.setCommand(command);
			theJoinParser.setCommand(command);
			tablename = "";
			joinTableName = "";
			theLimit = "";
			theJoin = Join{};
			descending = false;
			theJoinIsCrossJoin = false;
		}

		StatusResult doExecute(View& aView) {
			StatusResult theResult{ Errors::noError };
			if (!appController.usingDatabase.has_value()) return Errors::noDatabaseSelected;
			theResult = appController.usingDatabase.value().select(aView, tablename, dbQuery);
			return theResult;
		};

	protected:
		bool theJoinIsCrossJoin;
		bool descending;
		DBQuery dbQuery;
		DataProvider theField; 
		PhraseParser theWhereParser;
		PhraseParser theLimitParser;
		PhraseParser theOrderParser;
		PhraseParser theJoinParser;
		Join theJoin;
		std::string theLimit;
		std::string tablename;
		std::string joinTableName;
	};

}
#endif /* Select_hpp */