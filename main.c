#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h> 
#include <stdint.h> 
#include <threads.h>
#include <stdarg.h>
#include <errno.h>
#include <unistd.h>

#define ASSERT(condition)                \
do {                                     \
   if(!(condition))                      \
   {                                     \
      fprintf                            \
      (                                  \
      stderr,                            \
      "[ASSERTION FAIL] "                \
      "content: %s | "                   \
      "file: %s | "                      \
      "line: %d | "                      \
      "\n",                              \
                                         \
      #condition, __FILE__, __LINE__     \
      );                                 \
      abort();                           \
   }                                     \
} while(0)                               \


#define KEYWORDS               \
   X(IntegerKeyword, "int")    \
   X(FloatKeyword,   "float")  \
   X(StringKeyword,  "string") \
   X(BoolKeyword,    "bool")   \
   X(IfKeyword,      "if")     \
   X(ElseKeyword,    "else")   \
   X(WhileKeyword,   "while")  \
   X(TrueKeyword,    "true")   \
   X(FalseKeyword,   "false")  \
   X(ReturnKeyword,  "return")
// NOTE/TODO: make true & false keyword just boolean literals
// btw: what is a keyword? what is a literal?

#define TOKENS             \
   X(NoneYet,        NULL) \
   X(Identifier,     NULL) \
   X(Assignment,     NULL) \
   X(IntegerLiteral, NULL) \
   X(FloatLiteral,   NULL) \
   X(StringLiteral,  NULL) \
   X(Comment,        NULL) \
   X(MoreThan,       NULL) \
   X(LessThan,       NULL) \
   X(MoreOrEqual,    NULL) \
   X(LessOrEqual,    NULL) \
   X(Equal,          NULL) \
   X(Inequal,        NULL) \
   X(Negation,       NULL) \
   X(PlusOperator,   NULL) \
   X(MinusOperator,  NULL) \
   X(MultOperator,   NULL) \
   X(DivOperator,    NULL) \
   X(ExpOperator,    NULL) \
   X(If,             NULL) \
   X(Else,           NULL) \
   X(ParenOpen,      NULL) \
   X(ParenClose,     NULL) \
   X(BracketOpen,    NULL) \
   X(BracketClose,   NULL) \
   X(Comma,          NULL) \
   X(AndOperator,    NULL) \
   X(ModOperator,    NULL) \
   X(EndOfTokens,    NULL) \
   X(StatementEnd,   NULL) \
   X(OrOperator,     NULL) \
   KEYWORDS	
   
/* part vector */
struct vector
{
  size_t element_count;
  size_t capacity;
  size_t element_size;
  void*  data_ptr;
};

// NOTE/TODO: the vector might be poorly designed / used.
// Decide how the data is stored, received, returned - pointer, value, vector-managed, externally-managed.
struct vector*
vector_create(size_t single_element_size)
{
   struct vector* vector     = malloc(sizeof(struct vector));
   ASSERT(NULL != vector);

   size_t initial_vector_capacity = 4;
                                  /*      NOTE: overflow could happen here      */
   size_t initial_vector_size     = initial_vector_capacity * single_element_size;
   void*  data_ptr                = malloc(initial_vector_size);
   ASSERT(NULL != data_ptr);

   vector->element_count        = 0;
   vector->capacity             = initial_vector_capacity;
   vector->element_size         = single_element_size;
   vector->data_ptr             = data_ptr;

   return vector;
}

void
vector_append(struct vector* self, void* element_ptr)
{
   if(self->element_count == self->capacity)
   {
      size_t new_capacity  = self->capacity * 2;
      size_t new_byte_size = new_capacity   * self->element_size;

      void* new_data_ptr = realloc(self->data_ptr, new_byte_size);
      ASSERT(NULL != new_data_ptr);
      self->data_ptr = new_data_ptr;
      self->capacity = new_capacity;
   }

   void *first_empty_space_ptr =
       (char*)self->data_ptr + (self->element_size * self->element_count);

   memcpy(first_empty_space_ptr, element_ptr, self->element_size);
   self->element_count = self->element_count + 1;
}

void*
vector_get(struct vector* self, size_t index)
{
   ASSERT((index == 0 && self->element_count == 0) || index < self->element_count);
   return ((char*)self->data_ptr) + (self->element_size * index);
}

void
vector_pop(struct vector* self)
{
   ASSERT(self->element_count > 0);
   --self->element_count;
}

void
vector_free(struct vector* self)
{
   free(self->data_ptr);
   free(self);
}

/* part lexer */
enum TokenKind
{
   #define X(name, str_value) name,
   TOKENS
   #undef X
};

#define LEX_RESULT_CODE  \
   X(AllGood)            \
   X(DifferentExpected)  \
   X(Missing)            \
   X(InvalidCharacter)

enum LexResultCode
{
   #define X(name) name,
   LEX_RESULT_CODE
   #undef X
};

struct LexResult
{
   enum LexResultCode code;
   // when result != AllGood
   char* error_message;
}; 

char*
token_kind_to_str(enum TokenKind kind)
{
   #define X(name, str_value) if(kind == name) { static char* variable = #name; return variable; }
   TOKENS
   #undef X

   ASSERT("no execution path leads here" && 0);
}

struct Token
{
   enum TokenKind kind;
   char* value_ptr;
   size_t len;
   size_t start_line;   // 1 indexed
   size_t start_column; // 1 indexed
};

bool
is_alpha(char character)
{
   bool is_uppercase_ascii = character >= 65 && character <= 90;
   bool is_lowercase_ascii = character >= 97 && character <= 122;

   if(is_uppercase_ascii || is_lowercase_ascii)
   {
      return true;
   }

   return false;
}

bool
is_numeric(char character)
{
   return character >= 48 && character <= 57;
}

struct Lexer
{
   struct vector* tokens;

   size_t current_index;
   char current_character;
   char* characters;
   size_t character_count;
   bool end_of_characters;

   size_t current_file_line_1indexed;
   size_t current_file_column_1indexed;
};

struct Lexer*
lexer_create(char* characters, size_t character_count)
{
   struct Lexer* lexer          = malloc(sizeof(struct Lexer));
   struct vector* tokens_vector = vector_create(sizeof(struct Token));
   ASSERT(lexer != NULL);

   lexer->characters        = characters;
   lexer->tokens            = tokens_vector;
   lexer->character_count   = character_count;
   lexer->end_of_characters = false;

   lexer->current_index     = 0;
   lexer->current_character = lexer->characters[0];

   lexer->current_file_line_1indexed = 1;
   lexer->current_file_column_1indexed = 1;

   return lexer;
}

/* does not deallocate data under received pointer to characters */
void
lexer_free(struct Lexer* self)
{
   vector_free(self->tokens);
   free(self);
}

void
lexer_save_token(struct Lexer* self, struct Token token)
{
   size_t token_start_line   = self->current_file_line_1indexed;
   size_t token_start_column = self->current_file_column_1indexed - token.len;

   ASSERT(token_start_column >= 1);
   ASSERT(token_start_line   >= 1);

   token.start_line   = token_start_line;
   token.start_column = token_start_column;

   vector_append(self->tokens, &token);
}

void
lexer_advance(struct Lexer* self)
{
   self->current_file_column_1indexed++;
   if(self->current_character == '\n')
   {
      self->current_file_line_1indexed++;
      self->current_file_column_1indexed = 1;
   }

   if(self->current_index + 1 < self->character_count)
   {
      self->current_index++;
      self->current_character = self->characters[self->current_index];
      return;
   };

   self->end_of_characters = true;
   return;
}

char*
lexer_peek(struct Lexer* self)
{
   if(self->current_index + 1 < self->character_count)
   {
      return &self->characters[self->current_index + 1];
   }

   return NULL;
}

enum TokenKind
str_to_keyword(char* str, size_t str_len)
{
   #define X(keyword_enum, keyword_str)                                                \
      if(strlen(keyword_str) == str_len && 0 == strncmp(keyword_str, str, str_len))    \
      {                                                                                \
         return keyword_enum;                                                          \
      };
   KEYWORDS
   #undef X

   // no keyword matches
   return -1;
}

void
lexer_identifier_or_keyword(struct Lexer* self)
{
   char*  start_ptr               = self->characters + self->current_index;
   size_t lexeme_length           = 1; // single char initially
   struct Token established_token;
   lexer_advance(self);

   while(!self->end_of_characters && ('_' == self->current_character || is_alpha(self->current_character) || is_numeric(self->current_character)))
   {
      ++lexeme_length; 
      lexer_advance(self);
   }

   enum TokenKind kw = str_to_keyword(start_ptr, lexeme_length);

   if(-1 != (int)kw)
   {
      established_token.value_ptr = start_ptr;
      established_token.len       = lexeme_length;
      established_token.kind      = kw;

      lexer_save_token(self, established_token);         
      return;
      
   }

   established_token.value_ptr = start_ptr;
   established_token.len       = lexeme_length;
   established_token.kind      = Identifier;

   lexer_save_token(self, established_token);
}

struct LexResult
lexer_number(struct Lexer* self)
{
   char*  start_ptr            = self->characters + self->current_index;
   size_t lexeme_length        = 1; // single char initially

   // integer literal
   lexer_advance(self);
   while(!self->end_of_characters && is_numeric(self->current_character))
   {
      ++lexeme_length; 
      lexer_advance(self);
   }

   struct Token identified_token =
   {
     .value_ptr = start_ptr,
     .len       = lexeme_length,
     .kind      = IntegerLiteral,
   };

   // float literal expansion 
   if(self->current_character == '.')
   {
      lexer_advance(self);
      lexeme_length += 1;

      if(!is_numeric(self->current_character))
      {      
         static char error_message[256];
         snprintf
         (
            error_message, sizeof(error_message),
            "unexpected character '%c' on line %zu, column %zu following float dot '.', expected digits to follow",
            self->current_character, self->current_file_line_1indexed, self->current_file_column_1indexed
         );

         return
         (struct LexResult)
         {
            .code = DifferentExpected,
            .error_message = error_message
         };
      }

      while(!self->end_of_characters && is_numeric(self->current_character))
      {
         ++lexeme_length; 
         lexer_advance(self);         
      }

      identified_token.kind      = FloatLiteral;
      identified_token.len       = lexeme_length;
      identified_token.value_ptr = start_ptr;
      
   }

   lexer_save_token(self, identified_token);

   return
   (struct LexResult)
   {
      .code = AllGood,
      .error_message = NULL
   };
}

struct LexResult
lexer_string(struct Lexer* self)
{
   char* start_ptr = self->characters + self->current_index;
   size_t lexeme_length = 1; // single char initially
   struct Token established_token;

   lexer_advance(self);

   while(!self->end_of_characters && self->current_character != '"')
   {
      ++lexeme_length;
      lexer_advance(self);
   }

   if(self->current_character != '"')
   {
      static char error_message[256];
      snprintf
      (
         error_message, sizeof(error_message),
         "missing string ending for string starting at line %zu, column %zu",
         self->current_file_line_1indexed, self->current_file_column_1indexed
      );
      return
      (struct LexResult)
      {
         .code          = Missing,
         .error_message = error_message,
      };
      
   }
   // NOTE: include enclosing quote into lexeme, kinda messy control flow but to be refactored later
   lexer_advance(self); 
   ++lexeme_length; 

   established_token.value_ptr = start_ptr;
   established_token.len       = lexeme_length;
   established_token.kind      = StringLiteral;

   lexer_save_token(self, established_token);

   return
   (struct LexResult)
   {
      .code          = AllGood,
      .error_message = NULL,
   };
}


char*
lex_result_to_str(enum LexResultCode code)
{
   #define X(name) if(code == name) { static char* variable = #name; return variable; }
   LEX_RESULT_CODE
   #undef X

   ASSERT("no execution path leads here" && false);
}
   
struct LexResult
lexer_lex(struct Lexer* self)
{
   char magic_compiler_blocker = '\\';
   
   while(!(self->end_of_characters))
   {
      if(self->current_character == magic_compiler_blocker)
      {
         break;
      }

      if(self->current_character == ' '
         ||
         self->current_character == '\n'
         ||
         self->current_character == '\t')
      {
         lexer_advance(self);
         continue;
      }

      if(self->current_character == ';')
      {
         struct Token identifier_token =
         {
           .value_ptr = self->characters + self->current_index,
           .len       = 1,
           .kind      = StatementEnd,           
         };

         // NOTE/TODO: in this and every other place
         // order of 1) advance 2) save is important for
         // internal lexer_save_token() mechanism of calculating
         // token column and line in the column
         //
         // if the order is reversed to:
         // 1) save
         // 2) advance
         // 
         // then the start_column of a token will point to a character
         // right before the first character of the token.
         //
         // this is very flaky and highly unexplicit dependency.
         // the lexer structer will need to be redesigned to avoid this.
         lexer_advance(self);
         lexer_save_token(self, identifier_token);
         continue;
      }

      if(self->current_character == '^')
      {
         struct Token identifier_token =
         {
           .value_ptr = self->characters + self->current_index,
           .len       = 1,
           .kind      = ExpOperator,           
         };

         lexer_advance(self);
         lexer_save_token(self, identifier_token);
         continue;
      }      

      if(self->current_character == '#')
      {
         size_t lexeme_length = 1;
         char* start_ptr = self->characters + self->current_index;

         lexer_advance(self);

         while(!self->end_of_characters && '\n' != self->current_character)
         {
            ++lexeme_length;
            lexer_advance(self);
         }

         struct Token token =
         {
            .kind      = Comment,
            .len       = lexeme_length,
            .value_ptr = start_ptr
         };

         lexer_save_token(self, token);
         continue;
      }

      if(self->current_character == '"')
      {
         struct LexResult result = lexer_string(self);
         if(result.code != AllGood) { return result; }
         continue;
      }      

      if(is_alpha(self->current_character))
      {
         lexer_identifier_or_keyword(self);
         continue;
      }

      if(is_numeric(self->current_character))
      {
         struct LexResult result = lexer_number(self);
         if(result.code != AllGood) { return result; }
         continue;
      }

      if(self->current_character == '>')
      {
         char* lexeme_ptr = self->characters + self->current_index;
         struct Token established_token;

         lexer_advance(self);

         if(self->current_character == '=')
         {
            established_token.len        = 2;
            established_token.kind       = MoreOrEqual;
            established_token.value_ptr  = lexeme_ptr;
            // prepare the next one
            lexer_advance(self);
         }
         else
         {
            established_token.len        = 1;
            established_token.kind       = MoreThan;
            established_token.value_ptr  = lexeme_ptr;                    
         }
         lexer_save_token(self, established_token);
         continue;
      }

      if(self->current_character == '=')
      {
         char* lexeme_ptr = self->characters + self->current_index;
         struct Token established_token;

         lexer_advance(self);

         if(self->current_character == '=')
         {
            established_token.len        = 2;
            established_token.kind       = Equal;
            established_token.value_ptr  = lexeme_ptr;
            // prepare the next one
            lexer_advance(self);
         }
         else
         {
            established_token.len        = 1;
            established_token.kind       = Assignment;
            established_token.value_ptr  = lexeme_ptr;            
         }
         lexer_save_token(self, established_token);
         continue;
      }      

      if(self->current_character == '<')
      {
         char* lexeme_ptr = self->characters + self->current_index;
         struct Token established_token;

         lexer_advance(self);

         if(self->current_character == '=')
         {
            established_token.len        = 2;
            established_token.kind       = LessOrEqual;
            established_token.value_ptr  = lexeme_ptr;
            // prepare the next one
            lexer_advance(self);
         }
         else
         {
            established_token.len        = 1;
            established_token.kind       = LessThan;
            established_token.value_ptr  = lexeme_ptr;                    
         }
         lexer_save_token(self, established_token);
         continue;
      }

      if(self->current_character == '+')
      {
         struct Token established_token =
         {
            .kind      = PlusOperator,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }

      if(self->current_character == '-')
      {
         struct Token established_token =
         {
            .kind      = MinusOperator,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }

      if(self->current_character == '-')
      {
         struct Token established_token =
         {
            .kind      = ExpOperator,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }      

      if(self->current_character == '*')
      {
         struct Token established_token =
         {
            .kind      = MultOperator,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }

      if(self->current_character == '%')
      {
         struct Token established_token =
         {
            .kind      = ModOperator,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }      
      
      if(self->current_character == '(')
      {
         struct Token established_token =
         {
            .kind      = ParenOpen,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }

      if(self->current_character == ')')
      {
         struct Token established_token =
         {
            .kind      = ParenClose,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }      

      if(self->current_character == '{')
      {
         struct Token established_token =
         {
            .kind      = BracketOpen,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }

      if(self->current_character == '}')
      {
         struct Token established_token =
         {
            .kind      = BracketClose,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }

      if(self->current_character == ',')
      {
         struct Token established_token =
         {
            .kind      = Comma,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }

      if(self->current_character == '/')
      {
         struct Token established_token =
         {
            .kind      = DivOperator,
            .len       = 1,
            .value_ptr = (char*)self->characters + self->current_index
         };

         lexer_advance(self); // prepare next
         lexer_save_token(self, established_token);
         continue;
      }

      if(self->current_character == '!')
      {
         struct Token established_token;
         char* value_ptr = self->characters + self->current_index;

         lexer_advance(self);
         if('=' == self->current_character)
         {
            established_token.kind      = Inequal;
            established_token.len       = 2;
            established_token.value_ptr = value_ptr;
            lexer_advance(self); // prepare next
         }
         else
         {
            established_token.kind      = Negation;
            established_token.len       = 1;
            established_token.value_ptr = value_ptr;
         }
            
         lexer_save_token(self, established_token);
         continue;
      }      

      if('&' == self->current_character)
      {
         char* value_ptr = (char*)self->characters + self->current_index;
         lexer_advance(self);

         if('&' == self->current_character)
         {
            struct Token established_token =
            {
               .kind      = AndOperator,
               .len       = 2,
               .value_ptr = value_ptr
            };
            
            lexer_advance(self); // prepare next
            lexer_save_token(self, established_token);
            continue;
         }

         static char error_message[256];
         snprintf
         (
            error_message, sizeof(error_message),
            "unexpected character '%c' encountered on line %zu, column %zu. '&' should be followed by another '&' to create an AND statement",
            self->current_character, self->current_file_line_1indexed, self->current_file_column_1indexed
         );

         return
         (struct LexResult)
         {
         .code          = DifferentExpected,
         .error_message = error_message
         };
      }

      if('|' == self->current_character)
      {
         char* value_ptr = (char*)self->characters + self->current_index;
         lexer_advance(self);

         if('|' == self->current_character)
         {
            struct Token established_token =
            {
               .kind      = OrOperator,
               .len       = 2,
               .value_ptr = value_ptr
            };
            
            lexer_advance(self); // prepare next
            lexer_save_token(self, established_token);
            continue;
         }

         static char error_message[256];
         snprintf
         (
            error_message, sizeof(error_message),
            "unexpected character '%c' encountered on line %zu, column %zu. '|' should be followed by another '|' to create an AND statement",
            self->current_character, self->current_file_line_1indexed, self->current_file_column_1indexed
         );

         return
         (struct LexResult)
         {
         .code          = DifferentExpected,
         .error_message = error_message
         };
      }
      
      
      static char error_message[256];
      snprintf
      (
         error_message, sizeof(error_message),
         "invalid character '%c' encountered on line %zu, column %zu",
         self->current_character, self->current_file_line_1indexed, self->current_file_column_1indexed
      );

      return
      (struct LexResult)
      {
      .code          = InvalidCharacter,
      .error_message = error_message
      };
   }

   struct Token end_of_tokens =
   {
      .kind         = EndOfTokens,
      .value_ptr    = NULL,
      .len          = 0,
      .start_line   = self->current_file_line_1indexed,
      .start_column = self->current_file_column_1indexed
   };
   lexer_save_token(self, end_of_tokens);

   return
   (struct LexResult)
   {
   .code          = AllGood,
   .error_message = NULL
   };
}

/* part parser */
#define NODE_TYPES                         \
        X(NodeScope)                       \
        X(NodeVariableBind)                \
        X(NodeComment)                     \
        X(NodeVariableRebind)              \
        X(NodeValue)                       \
        X(NodeUnary)                       \
        X(NodeBinary)                      \
        X(NodeIf)                          \
        X(NodeElseIf)                      \
        X(NodeElse)                        \
        X(NodeFunctionCall)                \
        X(NodeReturn)                      \
        X(NodeFunctionDefinition)          \
        X(NodeFunctionArgumentDeclaration) \
        X(NodeWhile)         

enum NodeKind
{
   #define X(name) name,
   NODE_TYPES
   #undef X
};

// OPERATOR, PRECEDENCE, ASSOCIATIVITY, TOKEN         
#define OPERATORS                                           \
   X(OperatorOr,          3, NONE,  OrOperator)             \
   X(OperatorAnd,         4, NONE,  AndOperator)            \
   X(OperatorUnequal,     8, LEFT,  Inequal)                \
   X(OperatorEqual,       8, LEFT,  Equal)                  \
   X(OperatorMoreOrEqual, 9, LEFT,  MoreOrEqual)            \
   X(OperatorLessOrEqual, 9, LEFT,  LessOrEqual)            \
   X(OperatorMoreThan,    9, LEFT,  MoreThan)               \
   X(OperatorLessThan,    9, LEFT,  LessThan)               \
   X(OperatorPlus,        11, LEFT,  PlusOperator)          \
   X(OperatorMinus,       11, LEFT,  MinusOperator)         \
   X(OperatorMult,        12, LEFT,  MultOperator)          \
   X(OperatorDiv,         12, LEFT,  DivOperator)           \
   X(OperatorMod,         12, LEFT,  ModOperator)           \
   X(OperatorExp,         13, RIGHT, ExpOperator)           \
   X(OperatorNeg,         2137, NONE,  Negation)
   // NOTE/TODO: neg operator precedence is not used anywhere


enum OperatorKind
{
   #define X(operator_type, precedence, associativity, token) operator_type,
   OPERATORS
   #undef X
};

enum Associativity
{
   LEFT,
   RIGHT,
   NONE
};
   

struct Operator
{
   enum OperatorKind operator;
   enum Associativity associativity;
   size_t precedence;
};
   

struct Operator
token_to_operator(enum TokenKind token_kind)
{
   #define X(operator_type, precedence_level, operator_associativity, token)  \
   if(token_kind == token)                                                    \
   {                                                                          \
      return (struct Operator)                                                \
      {                                                                       \
       .operator      = operator_type,                                        \
       .precedence    = precedence_level,                                     \
       .associativity = operator_associativity                                \
      };                                                                      \
   };                                                             
   OPERATORS
   #undef X

   ASSERT("no execution path leads here" && false);
}

static enum TokenKind operator_tokens[] = {
#define X(operator_type, precedence_level, operator_associativity, token) \
token,
   OPERATORS
#undef X
};


char*
node_kind_to_str(enum NodeKind kind)
{
   #define X(name) if(kind == name) { static char* variable = #name; return variable; }
   NODE_TYPES
   #undef X

   ASSERT("no execution path leads here" && false);
}

struct Node;

struct NodeScope
{
   struct vector* nodes_ptr;
};

struct NodeVariableBind
{
   struct Token* identifier_ptr;
   struct Token* type_ptr;
   struct Node*  value_expr_ptr;
};

struct NodeVariableRebind
{
   struct Token* identifier_ptr;
   struct Node*  value_expr_ptr;
};

struct NodeBinary
{
   struct Token*   token_ptr;
   struct Operator operator;
   struct Node*    left;
   struct Node*    right;
};

struct NodeUnary
{
   struct Token* token_ptr;
   struct Node*  child;
   struct Operator operator;
};

struct NodeValue
{
   struct Token* token_ptr;
};

struct NodeWhile
{
   struct Token* token_ptr;
   struct Node*  condition_expr;
   struct Node*  scope;
};

struct NodeFunctionCall
{
   struct Token*  identifier_ptr;
   struct vector* list_of_arguments_expr;
};

struct NodeFunctionDefinition
{
   struct Token* type_ptr;
   struct Token* identifier_ptr;
   struct vector* arg_list;

   // NOTE/TODO: functions can have other functions?
   // should all scopes be equal?
   // module scope, function scope, loop scope
   struct Node* scope;
};

struct NodeFunctionArgumentDeclaration
{
   struct Token* type_ptr;
   struct Token* identifier_ptr;
};

struct NodeIf
{
   struct Token*   token_ptr;
   struct Node*    condition_expr;
   struct Node*    scope;
   struct vector*  else_ifs;
   struct Node*    else_ptr;
};

struct NodeReturn
{
   struct Token*   token_ptr;
   struct Node*    return_expr;
};

struct NodeElseIf
{
   struct Token*   else_token_ptr;
   struct Token*   if_token_ptr;
   struct Node*    condition_expr;
   struct Node*    scope;
};

struct NodeElse
{
   struct Token*   token_ptr;
   struct Node*    scope;
};

struct NodeComment
{
   struct Token* token_ptr;
};

struct Node
{
   enum NodeKind kind;

   // NOTE/TODO: data variable is kinda awkward
   union
   {
      struct NodeScope          node_scope;

      // NOTE/TODO: are separate nodes for bind and rebind needed?
      struct NodeVariableBind   node_variable_bind;
      struct NodeVariableRebind node_variable_rebind;

      struct NodeBinary         node_binary;

      // NOTE/TODO: implement unary, like actually
      struct NodeUnary          node_unary;
      struct NodeValue          node_value;

      // NOTE/TODO: while and ifare very similar, should merge?
      // (<expr>) { <scope> }
      struct NodeWhile          node_while;
      struct NodeIf             node_if;
      struct NodeElseIf         node_else_if;
      struct NodeElse           node_else;

      // NOTE/TODO: probably overcomplicated
      struct NodeFunctionCall  node_function_call;
      struct NodeFunctionDefinition node_function_definition;
      struct NodeFunctionArgumentDeclaration node_function_argument_declaration;
      struct NodeReturn node_return;

      // NOTE/TODO: rethink whether there needs to be a comment node
      struct NodeComment        node_comment;
   } data;
};

struct Node*
node_create(void)
{
   struct Node* node_ptr = malloc(sizeof(struct Node));
   ASSERT(node_ptr != NULL);
   return node_ptr;
}

struct Parser
{
   struct vector* tokens;
   struct Token*  current_token;
   size_t         token_index;
   struct Node*   root_node_ptr;
};

struct Parser*
parser_create(struct vector* tokens)
{
   // parser init
   struct Parser*  parser = malloc(sizeof(struct Parser));
   ASSERT(NULL != parser);

   parser->tokens = tokens;

   return parser;
}

// NOTE/TODO: implement actual freeing
void
parser_free(void)
{
   return;
}

void
parser_advance(struct Parser* self)
{
   ASSERT(self->token_index + 1 < self->tokens->element_count);

   self->token_index = self->token_index + 1;
   self->current_token = vector_get(self->tokens, self->token_index);
}

void
parser_assert(struct Parser* self, enum TokenKind expected_kind)
{
   if(self->current_token->kind != expected_kind)
   {
      fprintf
      (
        stderr,
        "[PARSE ERROR] expected '%s', received '%s' at line %zu, column %zu\n",
        token_kind_to_str(expected_kind), token_kind_to_str(self->current_token->kind),
        self->current_token->start_line, self->current_token->start_column
      );
      abort();
   }
}

void
parser_assert_one_of(struct Parser* self, enum TokenKind *expected_kinds, size_t count)
{
   bool found = false;
   for(size_t i = 0; i < count; i++)
   {
      enum TokenKind expected_kind = expected_kinds[i];
      if(expected_kind == self->current_token->kind)
      {
         found = true;
      }
   }

   if(!found)
   {
      fprintf(stderr, "[PARSE ERROR] expected one of: ");

      for(size_t i = 0; i < count; i++)
      {
         enum TokenKind expected_kind = expected_kinds[i];
         fprintf(stderr, "%s, ", token_kind_to_str(expected_kind));
      }
      // NOTE/TODO: error messages kinda suck, sometimes token_kind_to_str() makes an assertion that
      // covers up an underlying error
      fprintf
      (
        stderr, "but received '%s' at line %zu, column %zu\n",
         token_kind_to_str(self->current_token->kind), self->current_token->start_line, self->current_token->start_column
      );

      abort();
   }   
}

bool
parser_accept(struct Parser* self, enum TokenKind expected_kind)
{
   if(self->current_token->kind == expected_kind)
   {
      return true;
   }

   return false;
}

bool
parser_is_next(struct Parser* self, enum TokenKind expected_kind)
{
   // no tokens after end of tokens. ever.
   if(self->current_token == EndOfTokens)
   {
      ASSERT(self->token_index == self->tokens->element_count - 1);
      return false;
   }

   struct Token* next = vector_get(self->tokens, self->token_index + 1);

   // NOTE/TODO: what should asserts serve as?
   ASSERT(next != NULL);

   return next->kind == expected_kind;
}


bool
parser_accept_lookahead_of(struct Parser* self, size_t lookahead, enum TokenKind expected_kind)
{
   if(self->token_index + lookahead >= self->tokens->element_count)
   {
      return false;   
   }

   struct Token* next = vector_get(self->tokens, self->token_index + lookahead);

   // NOTE/TODO: what should asserts serve as?
   ASSERT(next != NULL);

   return next->kind == expected_kind;
}

bool
parser_accept_one_of(struct Parser* self, enum TokenKind *expected_kinds, size_t count)
{
   bool found = false;

   for(size_t i = 0; i < count; i++)
   {
      enum TokenKind expected_kind = expected_kinds[i];
      if(expected_kind == self->current_token->kind)
      {
         found = true;
      }
   }

   return found;
}


enum TokenKind types[] = { IntegerKeyword, StringKeyword, FloatKeyword, BoolKeyword };

struct Node* parser_parse_function_call(struct Parser* self);

// NOTE: add support for:
// - parenthesized expressions (2 + 2)
// - negative integers         2 + (-2)
// - function results?         int a = func(1, 2);
// - functions?                <func type> a = func;
struct Node*
parser_parse_expression(struct Parser* self)
{
   struct Node* ROOT = NULL;
   enum TokenKind expressionable_values[] = { IntegerLiteral, StringLiteral, FloatLiteral, TrueKeyword, FalseKeyword, Identifier };

   while(true)
   {
      // NOTE/TODO: !!!!abc won't work. sucks.
      struct Node *unary_prefix_node = NULL;
      if(parser_accept(self, Negation))
      {
         unary_prefix_node  = node_create();
         struct Operator op = token_to_operator(self->current_token->kind);

         unary_prefix_node->kind                      = NodeUnary;
         unary_prefix_node->data.node_unary.token_ptr = self->current_token;
         unary_prefix_node->data.node_unary.operator  = op;
         parser_advance(self);
      }

      struct Node* expr_node = NULL;

      if(parser_accept(self, Identifier) && parser_accept_lookahead_of(self, 1, ParenOpen))
      {
         expr_node = parser_parse_function_call(self);
      }
      else
      {
         expr_node = node_create();
         parser_assert_one_of(self, expressionable_values, sizeof(expressionable_values));
         expr_node->kind                      = NodeValue;
         expr_node->data.node_value.token_ptr = self->current_token;

         parser_advance(self);
      }

      if(unary_prefix_node != NULL)
      {
         unary_prefix_node->data.node_unary.child = expr_node;
         expr_node = unary_prefix_node;
      }

      if(ROOT == NULL)
      {
         ROOT = expr_node;
      }
      else
      {
         ROOT->data.node_binary.right = expr_node;
      }

      bool current_token_is_operator = parser_accept_one_of(self, operator_tokens, sizeof(operator_tokens)/sizeof(operator_tokens[0]));

      if(current_token_is_operator)
      {
         struct Node* op_node = node_create();
         struct Operator op = token_to_operator(self->current_token->kind);

         op_node->kind                       = NodeBinary;
         op_node->data.node_binary.token_ptr = self->current_token;
         op_node->data.node_binary.left      = ROOT;
         op_node->data.node_binary.right     = NULL;
         op_node->data.node_binary.operator  = op;

         ROOT=op_node;
         parser_advance(self);
      }
      else
      {
         break;
      }
   }

   struct Node* PARENT = NULL;
   struct Node* TRAVERSAL_ROOT = ROOT;

   // NOTE/TODO: traverses only binary nodes.
   // priority/precedence of unary nodes although specified in OPERATORS comes from the way
   // tree is built during construction.
   while(TRAVERSAL_ROOT->kind == NodeBinary && TRAVERSAL_ROOT->data.node_binary.left->kind == NodeBinary)
   {
      struct Node* LEFT_CHILD = TRAVERSAL_ROOT->data.node_binary.left;

      size_t TRAVERSAL_ROOT_PREC = TRAVERSAL_ROOT->data.node_binary.operator.precedence;
      size_t LEFT_CHILD_PREC = LEFT_CHILD->data.node_binary.operator.precedence;

      if(TRAVERSAL_ROOT_PREC > LEFT_CHILD_PREC || (TRAVERSAL_ROOT_PREC == LEFT_CHILD_PREC && TRAVERSAL_ROOT->data.node_binary.operator.associativity == RIGHT))
      {
         // swap current node with the left child's right child
         struct Node* tmp = LEFT_CHILD->data.node_binary.right;
         LEFT_CHILD->data.node_binary.right = TRAVERSAL_ROOT;
         TRAVERSAL_ROOT->data.node_binary.left = tmp;

         // set a new root in case current traversal was the first iteration
         if(TRAVERSAL_ROOT == ROOT)
         {
            ROOT = LEFT_CHILD;
         }
         TRAVERSAL_ROOT = LEFT_CHILD;
         if(PARENT != NULL)
         {
            PARENT->data.node_binary.left = LEFT_CHILD;
            PARENT = NULL;
            // NOTE/TODO: definitely suboptimal
            TRAVERSAL_ROOT = ROOT;
         }
      }
      else
      {
         PARENT = TRAVERSAL_ROOT;
         TRAVERSAL_ROOT = LEFT_CHILD;
      }
   }

   ASSERT(ROOT != NULL);
   return ROOT;
}

struct Node *parser_parse_scope(struct Parser *self);

struct Node*
parser_parse_variable_bind(struct Parser* self)
{
      struct Node* node = node_create();
      node->kind = NodeVariableBind;

      parser_assert_one_of(self, types, sizeof(types));

      node->data.node_variable_bind.type_ptr = self->current_token;
      parser_advance(self);

      parser_assert(self, Identifier);
      node->data.node_variable_bind.identifier_ptr = self->current_token;
      parser_advance(self);

      if(parser_accept(self, Assignment))
      {
         parser_advance(self);
         struct Node* expression = parser_parse_expression(self);
         ASSERT(expression != NULL);
         node->data.node_variable_bind.value_expr_ptr = expression;
      }
      else
      {
         node->data.node_variable_bind.value_expr_ptr = NULL;
      }

      parser_assert(self, StatementEnd);
      parser_advance(self);

      return node;
}

struct Node *
parser_parse_function_definition(struct Parser* self)
{
   struct Node* node = node_create();
   node->kind = NodeFunctionDefinition;

   parser_assert_one_of(self, types, sizeof(types));
   node->data.node_function_definition.type_ptr = self->current_token;
   parser_advance(self);

   parser_assert(self, Identifier);
   node->data.node_function_definition.identifier_ptr = self->current_token;
   parser_advance(self);

   parser_assert(self, ParenOpen);
   parser_advance(self);

   node->data.node_function_definition.arg_list = vector_create(sizeof(struct Node*));

   while(parser_accept_one_of(self, types, sizeof(types)))
   {
      struct Node *argument_node = node_create();
      argument_node->kind = NodeFunctionArgumentDeclaration;

      argument_node->data.node_function_argument_declaration.type_ptr = self->current_token;
      parser_advance(self);

      argument_node->data.node_function_argument_declaration.identifier_ptr = self->current_token;
      parser_advance(self);

      ASSERT(node != NULL);
      void* ptr_to_node_ptr = &argument_node;
      vector_append(node->data.node_function_definition.arg_list, ptr_to_node_ptr);

      if(parser_accept(self, Comma))
      {
         parser_advance(self);
         continue;
      }
      else
      {
         break;
      }
   }

   parser_assert(self, ParenClose);
   parser_advance(self);

   parser_assert(self, BracketOpen);
   parser_advance(self);

   struct Node* scope = parser_parse_scope(self);
   ASSERT(scope != NULL);
   node->data.node_function_definition.scope = scope;

   parser_assert(self, BracketClose);
   parser_advance(self);

   return node;
}

struct Node*
parser_parse_function_call(struct Parser* self)
{
   struct Node* node = node_create();
   node->kind = NodeFunctionCall;

   parser_assert(self, Identifier);
   node->data.node_function_call.identifier_ptr = self->current_token;
   parser_advance(self);

   parser_assert(self, ParenOpen);
   parser_advance(self);

   node->data.node_function_call.list_of_arguments_expr = vector_create(sizeof(struct Node*));
   
   if(parser_accept(self, ParenClose))
   {
      parser_advance(self);
      return node;
   }
   else
   {
      while(true)
      {
         struct Node* arg_call_expr = parser_parse_expression(self);

         void* ptr_to_node_ptr = &arg_call_expr;
         vector_append(node->data.node_function_call.list_of_arguments_expr, ptr_to_node_ptr);

         if(parser_accept(self, ParenClose)) { parser_advance(self); break; }

         parser_assert(self, Comma);
         parser_advance(self);         
      } 
   }

   return node;
}

struct Node*
parser_parse_variable_rebind(struct Parser* self)
{
      struct Node* node = node_create();
      node->kind = NodeVariableRebind;

      parser_assert(self, Identifier);
      node->data.node_variable_rebind.identifier_ptr = self->current_token;
      parser_advance(self);

      parser_assert(self, Assignment);
      parser_advance(self);

      struct Node* expression = parser_parse_expression(self);
      ASSERT(expression != NULL);
      node->data.node_variable_rebind.value_expr_ptr = expression;

      parser_assert(self, StatementEnd);
      parser_advance(self);

      return node;
}

struct Node *
parser_parse_if(struct Parser *self)
{
   struct Node *node = node_create();
   node->data.node_if.else_ifs = vector_create(sizeof(struct Node*));

   parser_assert(self, IfKeyword);
   node->data.node_if.token_ptr = self->current_token;
   parser_advance(self);

   parser_assert(self, ParenOpen);
   parser_advance(self);

   struct Node* expr_node = parser_parse_expression(self);

   parser_assert(self, ParenClose);
   parser_advance(self);

   parser_assert(self, BracketOpen);
   parser_advance(self);

   struct Node* if_scope = parser_parse_scope(self);

   parser_assert(self, BracketClose);
   parser_advance(self);

   node->kind = NodeIf;
   node->data.node_if.condition_expr = expr_node;
   node->data.node_if.scope = if_scope;

   // NOTE/TODO: else_if could be just separate token, merged together
   while(parser_accept(self, ElseKeyword) && parser_is_next(self, IfKeyword))
   {
      struct Node *else_if_node = node_create();
      else_if_node->kind = NodeElseIf;

      else_if_node->data.node_else_if.else_token_ptr = self->current_token;
      parser_advance(self);

      else_if_node->data.node_else_if.if_token_ptr = self->current_token;
      parser_advance(self);

      parser_assert(self, ParenOpen);
      parser_advance(self);

      struct Node *else_if_expr = parser_parse_expression(self);
      else_if_node->data.node_else_if.condition_expr = else_if_expr;

      parser_assert(self, ParenClose);
      parser_advance(self);
      

      parser_assert(self, BracketOpen);
      parser_advance(self);

      struct Node* else_if_scope = parser_parse_scope(self);

      parser_assert(self, BracketClose);
      parser_advance(self);

      else_if_node->data.node_else_if.scope = else_if_scope;
      else_if_node->data.node_else_if.scope = else_if_scope;

      ASSERT(node != NULL);
      void* ptr_to_node_ptr = &else_if_node;
      vector_append(node->data.node_if.else_ifs, ptr_to_node_ptr);
   }

   if(parser_accept(self, ElseKeyword) && !parser_is_next(self, IfKeyword))
   {
      struct Node *else_node = node_create();
      else_node->kind = NodeElse;
      else_node->data.node_else.token_ptr = self->current_token;
      parser_advance(self);

      parser_assert(self, BracketOpen);
      parser_advance(self);

      struct Node* else_scope = parser_parse_scope(self);

      parser_assert(self, BracketClose);
      parser_advance(self);

      else_node->data.node_else.scope = else_scope;

      node->data.node_if.else_ptr = else_node;
   }

   

   return node;
}

struct Node *
parser_parse_scope(struct Parser *self)
{
   struct Node* scope = node_create();
   scope->kind = NodeScope;
   scope->data.node_scope.nodes_ptr = vector_create(sizeof(struct Node*));

   while(true)
   {
      struct Node* node = NULL;

      if(parser_accept_one_of(self, types, sizeof(types)))
      {
         if(parser_accept_lookahead_of(self, 1, Identifier) && parser_accept_lookahead_of(self, 2, ParenOpen))
         {
            node = parser_parse_function_definition(self);
         }
         else
         {
            node = parser_parse_variable_bind(self);
         }
      }
      else if(parser_accept(self, Identifier) && parser_is_next(self, ParenOpen))
      {
         node = parser_parse_function_call(self);
         parser_assert(self, StatementEnd);
         parser_advance(self);
      }
      else if(parser_accept(self, Identifier))
      {
         node = parser_parse_variable_rebind(self);
      }
      else if(self->current_token->kind == WhileKeyword)
      {
         node = node_create();

         parser_assert(self, WhileKeyword);
         node->data.node_while.token_ptr = self->current_token;
         parser_advance(self);

         parser_assert(self, ParenOpen);
         parser_advance(self);

         struct Node* expr_node = parser_parse_expression(self);

         parser_assert(self, ParenClose);
         parser_advance(self);

         parser_assert(self, BracketOpen);
         parser_advance(self);

         struct Node* while_scope = parser_parse_scope(self);
      
         parser_assert(self, BracketClose);
         parser_advance(self);

         node->kind = NodeWhile;
         node->data.node_while.condition_expr = expr_node;
         node->data.node_while.scope = while_scope;
      }
      else if(self->current_token->kind == IfKeyword)
      {
         node = parser_parse_if(self);
      }
      else if(self->current_token->kind == Comment)
      {
         node = node_create();
         parser_assert(self, Comment);
         node->kind = NodeComment;
         node->data.node_comment.token_ptr = self->current_token;
         parser_advance(self);
      }
      else if(parser_accept(self, ReturnKeyword))
      {
         node = node_create();
         node->kind = NodeReturn;
         node->data.node_return.token_ptr = self->current_token;
         parser_advance(self);

         if(!parser_accept(self, StatementEnd))
         {
            struct Node *return_expr = parser_parse_expression(self);
            node->data.node_return.return_expr = return_expr;
         }
         else
         {
            node->data.node_return.return_expr = NULL;
         }

         parser_assert(self, StatementEnd);
         parser_advance(self);
      }
      else
      {
         break;
      }

      ASSERT(node != NULL);
      void* ptr_to_node_ptr = &node;
      vector_append(scope->data.node_scope.nodes_ptr, ptr_to_node_ptr);
   }

   return scope;
}

void
parser_parse(struct Parser* self)
{
   // initialize first token
   ASSERT(self->tokens->element_count > 0);
   self->token_index   = 0;
   self->current_token = vector_get(self->tokens, self->token_index);

   // parse the module scope
   self->root_node_ptr = parser_parse_scope(self);
   parser_assert(self, EndOfTokens);
}

/* part main */

// NOTE/TODO: horrendous code but it's just (maybe not JUST!) debugging
// clean up sometime (sometime = never)
void
debug_graphviz_node(struct Node* node, FILE *file)
{
   if(node == NULL)
   {
      char text[] = "\n    NULL";
      fwrite(text, sizeof(char), sizeof(text), file);
      return;
   }

   if(node->kind == NodeScope)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeScope\"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node);
      ASSERT(bytes_written > 0);
      
      fwrite(text, sizeof(char), bytes_written, file);
      for(size_t i = 0; i < node->data.node_scope.nodes_ptr->element_count;i++)
      {
         struct Node* scope_child_node = *((struct Node**)vector_get(node->data.node_scope.nodes_ptr, i));
         debug_graphviz_node(scope_child_node, file);

         char child_text[256];
         char child_literal[] = "\n    %lu -> %lu;";

         int child_bytes_written = snprintf(child_text, sizeof(child_text), child_literal, (uintptr_t*)node, (uintptr_t*)scope_child_node);

         fwrite(child_text, sizeof(char), child_bytes_written, file);

         ASSERT(child_bytes_written > 0);
      }
   }
   else if(node->kind == NodeVariableBind)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeVariableBind: %.*s %.*s \"];";
      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_variable_bind.type_ptr->len, node->data.node_variable_bind.type_ptr->value_ptr,
                                   (int) node->data.node_variable_bind.identifier_ptr->len, node->data.node_variable_bind.identifier_ptr->value_ptr);
      
      ASSERT(bytes_written > 0);
      fwrite(text, sizeof(char), bytes_written, file);

      debug_graphviz_node(node->data.node_variable_bind.value_expr_ptr, file);
      char child_text[256];
      char child_literal[] = "\n    %lu -> %lu;";

      struct Node* child_node = node->data.node_variable_bind.value_expr_ptr;
      int child_bytes_written = snprintf(child_text, sizeof(child_text), child_literal, (uintptr_t*)node, (uintptr_t*)child_node);

      fwrite(child_text, sizeof(char), child_bytes_written, file);

      ASSERT(child_bytes_written > 0);
   }
   else if(node->kind == NodeFunctionCall)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeFunctionCall: %.*s \"];";
      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_function_call.identifier_ptr->len, node->data.node_function_call.identifier_ptr->value_ptr);
      
      ASSERT(bytes_written > 0);
      fwrite(text, sizeof(char), bytes_written, file);

      for(size_t i = 0; i < node->data.node_function_call.list_of_arguments_expr->element_count; i++)
      {
         struct Node* scope_child_node = *((struct Node**)vector_get(node->data.node_function_call.list_of_arguments_expr, i));
         debug_graphviz_node(scope_child_node, file);

         char child_text[256];
         char child_literal[] = "\n    %lu -> %lu;";

         int child_bytes_written = snprintf(child_text, sizeof(child_text), child_literal, (uintptr_t*)node, (uintptr_t*)scope_child_node);

         fwrite(child_text, sizeof(char), child_bytes_written, file);

         ASSERT(child_bytes_written > 0);
      }      
   }   
   else if(node->kind == NodeVariableRebind)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeVariableBind: %.*s \"];";
      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_variable_rebind.identifier_ptr->len, node->data.node_variable_rebind.identifier_ptr->value_ptr);
      
      ASSERT(bytes_written > 0);
      fwrite(text, sizeof(char), bytes_written, file);

      debug_graphviz_node(node->data.node_variable_rebind.value_expr_ptr, file);
      char child_text[256];
      char child_literal[] = "\n    %lu -> %lu;";

      struct Node* child_node = node->data.node_variable_rebind.value_expr_ptr;
      int child_bytes_written = snprintf(child_text, sizeof(child_text), child_literal, (uintptr_t*)node, (uintptr_t*)child_node);

      fwrite(child_text, sizeof(char), child_bytes_written, file);

      ASSERT(child_bytes_written > 0);
   }
   
   else if(node->kind == NodeBinary)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeBinary: %.*s \"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_binary.token_ptr->len, node->data.node_binary.token_ptr->value_ptr);
      
      ASSERT(bytes_written > 0);

      char left_child_text[256];
      char left_child_literal[] = "\n    %lu -> %lu;";
      struct Node* child_node_left = node->data.node_binary.left;
      int left_child_bytes_written = snprintf(left_child_text, sizeof(left_child_text), left_child_literal, (uintptr_t*)node, (uintptr_t*)child_node_left);
      fwrite(left_child_text, sizeof(char), left_child_bytes_written, file);

      ASSERT(left_child_bytes_written > 0);      
      
      fwrite(text, sizeof(char), bytes_written, file);
      debug_graphviz_node(node->data.node_binary.left, file);

      char right_child_text[256];
      char right_child_literal[] = "\n    %lu -> %lu;";
      struct Node* child_node_right = node->data.node_binary.right;
      int right_child_bytes_written = snprintf(right_child_text, sizeof(right_child_text), right_child_literal, (uintptr_t*)node, (uintptr_t*)child_node_right);
      fwrite(right_child_text, sizeof(char), right_child_bytes_written, file);

      ASSERT(right_child_bytes_written > 0);      
      
      debug_graphviz_node(node->data.node_binary.right, file);      
   }
   else if(node->kind == NodeUnary)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeUnary: %.*s \"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_unary.token_ptr->len, node->data.node_unary.token_ptr->value_ptr);
      
      ASSERT(bytes_written > 0);

      char child_text[256];
      char child_literal[] = "\n    %lu -> %lu;";
      struct Node* child_node = node->data.node_unary.child;
      int child_bytes_written = snprintf(child_text, sizeof(child_text), child_literal, (uintptr_t*)node, (uintptr_t*)child_node);
      fwrite(child_text, sizeof(char), child_bytes_written, file);

      ASSERT(child_bytes_written > 0);      
      
      fwrite(text, sizeof(char), bytes_written, file);
      debug_graphviz_node(node->data.node_unary.child, file);

   }   
   else if(node->kind == NodeValue)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeValue: %.*s \"];";

      int bytes_written = -1;       

      // escape " " in string;
      // NOTE/TODO: does not escape anything else e.g. \n which graphviz will expect (and shouldnt)
      if(node->data.node_value.token_ptr->kind == StringLiteral)
      {
         size_t str_len = node->data.node_value.token_ptr->len;
         ASSERT(str_len >= 2);
         ASSERT(node->data.node_value.token_ptr->value_ptr[0] == '"');
         ASSERT(node->data.node_value.token_ptr->value_ptr[str_len - 1] == '"');

         bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node, (int) str_len - 2, node->data.node_value.token_ptr->value_ptr + 1);
      }
      else
      {

         bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                      (int) node->data.node_value.token_ptr->len, node->data.node_value.token_ptr->value_ptr);                    
      }

      ASSERT(bytes_written > 0);
      fwrite(text, sizeof(char), bytes_written, file);
   }
   else if(node->kind == NodeComment)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeComment: %.*s \"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_comment.token_ptr->len, node->data.node_comment.token_ptr->value_ptr);      
      ASSERT(bytes_written > 0);
      fwrite(text, sizeof(char), bytes_written, file);
   }
   else if(node->kind == NodeWhile)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeWhile: %.*s \"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_while.token_ptr->len, node->data.node_while.token_ptr->value_ptr);
      
      ASSERT(bytes_written > 0);

      char condition_expr_text[256];
      char condition_expr_literal[] = "\n    %lu -> %lu;";
      struct Node* condition_expr_node = node->data.node_while.condition_expr;

      int condition_expr_node_bytes_written = snprintf(condition_expr_text, sizeof(condition_expr_text), condition_expr_literal, (uintptr_t*)node, (uintptr_t*)condition_expr_node);
      fwrite(condition_expr_text, sizeof(char), condition_expr_node_bytes_written, file);

      ASSERT(condition_expr_node_bytes_written > 0);      
      
      fwrite(text, sizeof(char), bytes_written, file);
      debug_graphviz_node(node->data.node_while.condition_expr, file);

      char scope_expr_text[256];
      char scope_expr_literal[] = "\n    %lu -> %lu;";
      struct Node* scope_expr_node = node->data.node_while.scope;
      int scope_expr_node_bytes_written = snprintf(scope_expr_text, sizeof(scope_expr_text), scope_expr_literal, (uintptr_t*)node, (uintptr_t*)scope_expr_node);
      fwrite(scope_expr_text, sizeof(char), scope_expr_node_bytes_written, file);

      ASSERT(scope_expr_node_bytes_written > 0);      
      
      debug_graphviz_node(node->data.node_while.scope, file);      
   }
   else if(node->kind == NodeIf)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeIf: %.*s \"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_if.token_ptr->len, node->data.node_if.token_ptr->value_ptr);

      ASSERT(bytes_written > 0);

      char condition_expr_text[256];
      char condition_expr_literal[] = "\n    %lu -> %lu;";
      struct Node* condition_expr_node = node->data.node_if.condition_expr;

      int condition_expr_node_bytes_written = snprintf(condition_expr_text, sizeof(condition_expr_text), condition_expr_literal, (uintptr_t*)node, (uintptr_t*)condition_expr_node);
      fwrite(condition_expr_text, sizeof(char), condition_expr_node_bytes_written, file);

      ASSERT(condition_expr_node_bytes_written > 0);
      
      fwrite(text, sizeof(char), bytes_written, file);
      debug_graphviz_node(node->data.node_if.condition_expr, file);

      char scope_expr_text[256];
      char scope_expr_literal[] = "\n    %lu -> %lu;";
      struct Node* scope_expr_node = node->data.node_if.scope;
      int scope_expr_node_bytes_written = snprintf(scope_expr_text, sizeof(scope_expr_text), scope_expr_literal, (uintptr_t*)node, (uintptr_t*)scope_expr_node);
      fwrite(scope_expr_text, sizeof(char), scope_expr_node_bytes_written, file);      

      ASSERT(scope_expr_node_bytes_written > 0);      
      debug_graphviz_node(node->data.node_if.scope, file);

      char else_text[256];
      char else_literal[] = "\n    %lu -> %lu;";
      struct Node* else_node = node->data.node_if.else_ptr;
      int else_node_bytes_written = snprintf(else_text, sizeof(else_text), else_literal, (uintptr_t*)node, (uintptr_t*)else_node);
      fwrite(else_text, sizeof(char), else_node_bytes_written, file);      

      ASSERT(else_node_bytes_written > 0);      
      debug_graphviz_node(node->data.node_if.else_ptr, file);

      for(size_t i = 0; i < node->data.node_if.else_ifs->element_count; i++)
      {
         struct Node* scope_child_node = *((struct Node**)vector_get(node->data.node_if.else_ifs, i));
         debug_graphviz_node(scope_child_node, file);

         char child_text[256];
         char child_literal[] = "\n    %lu -> %lu;";

         int child_bytes_written = snprintf(child_text, sizeof(child_text), child_literal, (uintptr_t*)node, (uintptr_t*)scope_child_node);

         fwrite(child_text, sizeof(char), child_bytes_written, file);

         ASSERT(child_bytes_written > 0);
      }
      
   }
   else if(node->kind == NodeElseIf)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeElseIf \"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node);

      ASSERT(bytes_written > 0);

      char condition_expr_text[256];
      char condition_expr_literal[] = "\n    %lu -> %lu;";
      struct Node* condition_expr_node = node->data.node_else_if.condition_expr;

      int condition_expr_node_bytes_written = snprintf(condition_expr_text, sizeof(condition_expr_text), condition_expr_literal, (uintptr_t*)node, (uintptr_t*)condition_expr_node);
      fwrite(condition_expr_text, sizeof(char), condition_expr_node_bytes_written, file);

      ASSERT(condition_expr_node_bytes_written > 0);
      
      fwrite(text, sizeof(char), bytes_written, file);
      debug_graphviz_node(node->data.node_else_if.condition_expr, file);

      char scope_expr_text[256];
      char scope_expr_literal[] = "\n    %lu -> %lu;";
      struct Node* scope_expr_node = node->data.node_else_if.scope;
      int scope_expr_node_bytes_written = snprintf(scope_expr_text, sizeof(scope_expr_text), scope_expr_literal, (uintptr_t*)node, (uintptr_t*)scope_expr_node);
      fwrite(scope_expr_text, sizeof(char), scope_expr_node_bytes_written, file);      

      ASSERT(scope_expr_node_bytes_written > 0);      
      debug_graphviz_node(node->data.node_else_if.scope, file);
   }
   else if(node->kind == NodeElse)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeElse: %.*s \"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_else.token_ptr->len, node->data.node_else.token_ptr->value_ptr);

      ASSERT(bytes_written > 0);
      fwrite(text, sizeof(char), bytes_written, file);
      
      char scope_expr_text[256];
      char scope_expr_literal[] = "\n    %lu -> %lu;";
      struct Node* scope_expr_node = node->data.node_else.scope;
      int scope_expr_node_bytes_written = snprintf(scope_expr_text, sizeof(scope_expr_text), scope_expr_literal, (uintptr_t*)node, (uintptr_t*)scope_expr_node);
      fwrite(scope_expr_text, sizeof(char), scope_expr_node_bytes_written, file);

      ASSERT(scope_expr_node_bytes_written > 0);      
      debug_graphviz_node(node->data.node_else.scope, file);      
   }
   else if(node->kind == NodeFunctionDefinition)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeFunctionDefinition: %.*s %.*s \"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_function_definition.type_ptr->len, node->data.node_function_definition.type_ptr->value_ptr,
                                   (int) node->data.node_function_definition.identifier_ptr->len, node->data.node_function_definition.identifier_ptr->value_ptr);

      ASSERT(bytes_written > 0);
      fwrite(text, sizeof(char), bytes_written, file);
      
      char scope_expr_text[256];
      char scope_expr_literal[] = "\n    %lu -> %lu;";
      struct Node* scope_expr_node = node->data.node_function_definition.scope;
      int scope_expr_node_bytes_written = snprintf(scope_expr_text, sizeof(scope_expr_text), scope_expr_literal, (uintptr_t*)node, (uintptr_t*)scope_expr_node);
      fwrite(scope_expr_text, sizeof(char), scope_expr_node_bytes_written, file);

      ASSERT(scope_expr_node_bytes_written > 0);      
      debug_graphviz_node(node->data.node_function_definition.scope, file);

      fwrite(text, sizeof(char), bytes_written, file);

      for(size_t i = 0; i < node->data.node_function_definition.arg_list->element_count;i++)
      {
         struct Node* scope_child_node = *((struct Node**)vector_get(node->data.node_function_definition.arg_list, i));
         debug_graphviz_node(scope_child_node, file);

         char child_text[256];
         char child_literal[] = "\n    %lu -> %lu;";

         int child_bytes_written = snprintf(child_text, sizeof(child_text), child_literal, (uintptr_t*)node, (uintptr_t*)scope_child_node);

         fwrite(child_text, sizeof(char), child_bytes_written, file);

         ASSERT(child_bytes_written > 0);
      }
   }
   else if(node->kind == NodeFunctionArgumentDeclaration)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeFunctionArgumentDeclaration: %.*s %.*s \"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_function_argument_declaration.type_ptr->len, node->data.node_function_argument_declaration.type_ptr->value_ptr,
                                   (int) node->data.node_function_argument_declaration.identifier_ptr->len, node->data.node_function_argument_declaration.identifier_ptr->value_ptr);

      ASSERT(bytes_written > 0);
      fwrite(text, sizeof(char), bytes_written, file);   
   }
   else if(node->kind == NodeReturn)
   {
      char text[256];
      char literal[] = "\n    %lu [label=\"NodeReturn: %.*s \"];";

      int bytes_written = snprintf(text, sizeof(text), literal, (uintptr_t*)node,
                                   (int) node->data.node_return.token_ptr->len, node->data.node_return.token_ptr->value_ptr);

      ASSERT(bytes_written > 0);
      fwrite(text, sizeof(char), bytes_written, file);
      
      char return_expr_text[256];
      char return_expr_literal[] = "\n    %lu -> %lu;";
      struct Node* return_expr_node = node->data.node_return.return_expr;
      int return_expr_node_bytes_written = snprintf(return_expr_text, sizeof(return_expr_text), return_expr_literal, (uintptr_t*)node, (uintptr_t*)return_expr_node);
      fwrite(return_expr_text, sizeof(char), return_expr_node_bytes_written, file);

      ASSERT(return_expr_node_bytes_written > 0);      
      debug_graphviz_node(node->data.node_return.return_expr, file);      
   }   
}

void
debug_graphviz(struct Node *root)
{
   FILE* graphviz_file = fopen("./ast.dot", "w");
   if(graphviz_file == NULL)
   {
      printf("opening ast.dot file failed with errno: %d\n", errno);
      abort();
   }

   char start[] = "digraph {\n    bgcolor=\"#888888\"\n     node[shape=box];";
   fwrite(start, sizeof(char), sizeof(start), graphviz_file);

   debug_graphviz_node(root, graphviz_file);

   char end[] = "\n}";
   fwrite(end, sizeof(char), sizeof(end), graphviz_file);
   
   fclose(graphviz_file);
}

struct CodeGenerator
{
   struct Node* ast_root
};

struct CodeGenerator *
code_generator_create(struct Node *root)
{
   struct CodeGenerator *generator = malloc(sizeof(struct CodeGenerator));
   ASSERT(NULL != generator);
   generator->ast_root = root;

   return generator;
}

void
code_generator_generate(struct CodeGenerator *generator)
{
   fopen("./delight_output.asm", "w");
}

void
code_generator_free(struct CodeGenerator *generator)
{
   // NOTE/TODO: implement actual free
}

int
main(void)
{
   // read the file
   FILE* compiled_file = fopen("./delight-editor/start_parser", "r");

   if(NULL == compiled_file)
   {
      printf("file opening has failed");
      return -1;
   }

   size_t buffer_size = sizeof(char) * 4096;
   char *file_content_buffer = malloc(buffer_size);

   size_t fread_file_byte_count = fread(file_content_buffer, sizeof(char), buffer_size, compiled_file);
   if(0 != ferror(compiled_file))
   {
      printf("loading file into memory has failed");
      return -1;
   }

   // (f)lex
   struct Lexer* lexer = lexer_create(file_content_buffer, fread_file_byte_count);
   struct LexResult result = lexer_lex(lexer);

   if(result.code != AllGood)
   {
      printf("[LEXER ERROR][%s]: %s\n", lex_result_to_str(result.code), result.error_message);
      return -1;
   }

   for(size_t i = 0; i < lexer->tokens->element_count; i++)
   {
      struct Token *token = vector_get(lexer->tokens, i);
      
      printf
      (
       "kind '%s' | value: '%.*s' | length: '%zu' | line: '%zu' | column '%zu'\n",
       token_kind_to_str(token->kind),
       (int)token->len, (char*)token->value_ptr, token->len,
       token->start_line, token->start_column
      );
   }

   // (p)arse
   struct Parser* parser = parser_create(lexer->tokens);
   parser_parse(parser);

   debug_graphviz(parser->root_node_ptr);

   // code gen
   struct CodeGenerator *code_generator = code_generator_create(parser->root_node_ptr);
   code_generator_generate(code_generator);

   // (c)lean(up)
   code_generator_free(code_generator); // NOTE/TODO: implement actual free

   parser_free(); // NOTE/TODO: implement actual free

   // NOTE/TODO: parser relies on lexers tokens for certain nodes
   lexer_free(lexer);

   free(file_content_buffer);
   return 0;
}
