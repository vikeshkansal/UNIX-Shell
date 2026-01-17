#include "../../include/tokenizer.h"

void freeTokenSequence(TokSeq *tokenSequence) {
  for (int i = 0; i < tokenSequence->length; i++) {
    free(tokenSequence->array[i].token);
  }
  free(tokenSequence->array);
  free(tokenSequence);
}

TokSeq *tokenizer(char *inputSequence) {
  int inputLength = strlen(inputSequence);
  Token *tokens = (Token *)malloc(sizeof(Token) * 4096);
  int tokenIndex = 0;
  for (int i = 0; i < inputLength; i++) {

    if (inputSequence[i] == ' ' || inputSequence[i] == '\t')
      continue;

    else if (inputSequence[i] == '>') {
      if (inputSequence[i + 1] && inputSequence[i + 1] == '>')
        tokens[tokenIndex].token = strdup(">>");
      else
        tokens[tokenIndex].token = strdup(">");

      tokens[tokenIndex].type = REDIRECT_OUT;
      if (strcmp(tokens[tokenIndex].token, ">>") == 0)
        i++;
      tokenIndex++;
    }

    else if (inputSequence[i] == '<') {
      if (inputSequence[i + 1] && inputSequence[i + 1] == '<')
        tokens[tokenIndex].token = strdup("<<");
      else
        tokens[tokenIndex].token = strdup("<");

      tokens[tokenIndex].type = REDIRECT_IN;
      if (strcmp(tokens[tokenIndex].token, "<<") == 0)
        i++;
      tokenIndex++;
    }

    else if (inputSequence[i] == '|') {
      tokens[tokenIndex].token = strdup("|");
      tokens[tokenIndex].type = PIPE;
      tokenIndex++;
    }

    else if (inputSequence[i] == ';') {
      tokens[tokenIndex].token = strdup(";");
      tokens[tokenIndex].type = SEMICOLON;
      tokenIndex++;
    }

    else if (inputSequence[i] == '&') {
      tokens[tokenIndex].token = strdup("&");
      tokens[tokenIndex].type = AMPERSAND;
      tokenIndex++;
    }

    else {
      int nameLength = 0;
      while (i < inputLength && inputSequence[i] != ' ' &&
             inputSequence[i] != '\t' && inputSequence[i] != ';' &&
             inputSequence[i] != '|' && inputSequence[i] != '>' &&
             inputSequence[i] != '<' && inputSequence[i] != '&') {
        nameLength++;
        i++;
      }
      char *name = (char *)malloc(sizeof(char) * (nameLength + 1));
      strncpy(name, inputSequence + i - nameLength, nameLength);
      name[nameLength] = '\0';
      tokens[tokenIndex].token = name;
      tokens[tokenIndex].type = WORD;
      tokenIndex++;
      i--;
    }
  }
  TokSeq *tokenSequence = (TokSeq *)malloc(sizeof(TokSeq));
  tokenSequence->array = tokens;
  tokenSequence->length = tokenIndex;

  // for (int i = 0; i < tokenIndex; i++)
  //   printf("Token: %s, ID: %d\n", tokenSequence->array[i].token,
  //          tokenSequence->array[i].type);
  //
  return tokenSequence;
}

void printTokens(TokSeq *tokenSequence) {

  for (int i = 0; i < tokenSequence->length; i++)
    printf("Token: %s, ID: %d\n", tokenSequence->array[i].token,
           tokenSequence->array[i].type);
}
