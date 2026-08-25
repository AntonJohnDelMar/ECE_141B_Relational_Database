# Sprint 10 Retrospective - 6/7/24

## Logger

- We added loggers to a few places in our code. We use it as a trace in our select command because that is the main source of potential issues in our database. We also used loggers with our error view outputs. We can also are able to choose what log levels we want to display so we can say only show error logs if we want to check issues during debugging. 

## Refactoring 

### Dynamic View
- We now use a dynamic table view which is able to set the widths of a column based off the longest value in a table. 
- We also factored out view/decoration logic into View.hpp instead of having it in the database.

### HPP/CPP files
- We moved around method implementations which were in the HPP file into their respective CPP file.

### Join Support
- We can now handle multiple joins.
- We can also handle different kinds of Joins not tested (i.e. full outer, inner, cross).

### Time Support
- We can handle timestamps now, which is a data type not tested in the previous PAs.

### Select Table Attributes
- When selecting table attributes from multiple joins, you can specify which table the attribute comes from:

**BEFORE:**

`SELECT id, first_name, title FROM Users ...`

**AFTER:**

`SELECT Users.id, Users.first_name, Books.title FROM Users ...`

### Ambiguous Error Checking
- We made our row maps set in multimaps so that we can handle cases where tables have the same key (i.e. Users.id vs Books.id), we can verify ambiguity in a statement now.
- For example, if you joined Users and Books then select title or Books.title, both are valid because only Books has title, but if you select id it will be ambiguous, because both Users and Books has id. However, selecting Books.id and Users.id work just fine because of the table specification.
