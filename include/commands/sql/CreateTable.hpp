#ifndef CreateTable_hpp
#define CreateTable_hpp

#include "parser/PhraseParser.hpp"
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include "database/Schema.hpp"
#include "database/Attribute.hpp"

namespace ECE141 {

	static PhraseMap Variables {
	  {PhraseType::varchar_type, {Keywords::varchar_kw, Punctuations::leftparentheses_pu, TokenType::number, Punctuations::rightparentheses_pu}},
		{PhraseType::int_type, {Keywords::integer_kw}},
		{PhraseType::bool_type, {Keywords::boolean_kw}},
		{PhraseType::float_type, {Keywords::float_kw}},
		{PhraseType::timestamp_type, {Keywords::timestamp_kw}},
	};

	static PhraseMap VariableArguments {
		{PhraseType::not_null_arg, {Keywords::not_kw, Keywords::null_kw}},
		{PhraseType::primary_key_arg, {Keywords::primary_kw, Keywords::key_kw}},
		{PhraseType::auto_increment_arg, {Keywords::auto_increment_kw}},
		{PhraseType::default_arg, {Keywords::default_kw, WildCard::wild_card}},
	};

	struct CreateTableCommand : public CommandExecutableCRTP<CreateTableCommand> {

		CreateTableCommand(AppController& anAppController, Command* aCommand=nullptr) : 
											 CommandExecutableCRTP{anAppController, aCommand},
											 theVariableParser{PhraseParser::newPhrase(aCommand)},
											 attribute{} {
			theVariableParser
			.identifier(attribute.name, false)
			.phraseMap(Variables, [&](PhraseType theVarType) {
				switch (theVarType) {
					case PhraseType::float_type: attribute.type = DataTypes::float_type; break;
					case PhraseType::bool_type: attribute.type = DataTypes::bool_type; break;
					case PhraseType::timestamp_type: attribute.type = DataTypes::timestamp_type; break;
					case PhraseType::varchar_type: attribute.type = DataTypes::varchar_type; attribute.field_length = std::stoi(command->peek(-2).data); break;
					case PhraseType::int_type: attribute.type = DataTypes::int_type; break;
				}
			})
			.optionalMultiple()
			.phraseMap(VariableArguments, [&](PhraseType theVarArgType) {
				switch (theVarArgType) {
					case PhraseType::not_null_arg: attribute.nullable = true; break;
					case PhraseType::primary_key_arg: attribute.primary_key = true; break;
					case PhraseType::auto_increment_arg: attribute.auto_increment = true; break;
					case PhraseType::default_arg: attribute.default_val = command->peek(-1).data; break;
				}
			})
			.callback([&]() {
				schema.addAttribute(attribute);
				attribute = Attribute{};
				return StatusResult{ Errors::noError };
			});
		}

		void reset() override {
			theVariableParser.setCommand(command);
			schema = Schema{};
			attribute = Attribute{};
			tableName = "";
		}

		StatusResult doParse() { 
			return PhraseParser::newPhrase(command)
						 .keyword(Keywords::create_kw)
						 .keyword(Keywords::table_kw)
						 .identifier(schema.name, true)
						 .punctuation(Punctuations::leftparentheses_pu)
						 .commaSeparatedParsers(theVariableParser)
						 .punctuation(Punctuations::rightparentheses_pu)
						 .parse();
		}

		StatusResult doExecute(View& aView) {
			if (!appController.usingDatabase.has_value()) return Errors::noDatabaseSelected;
			return appController.usingDatabase.value().createTable(aView, schema.getName(), schema);
		};
	protected:
		std::string tableName;
		Attribute attribute;
		PhraseParser theVariableParser;
		Schema schema;
	};

}
#endif /* CreateTable_hpp */