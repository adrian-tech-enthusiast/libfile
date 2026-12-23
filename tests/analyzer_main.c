#include <stdio.h>
#include <stdlib.h>
#include "../include/filehelper_analyzer.h"

/**
 * The file that the program writes and reads.
 */
#define ANALYZER_FILE "build/analyzer_main.txt"

/**
 * Writes a text through a stream, and closes it.
 *
 * @param FILE *stream
 *   The stream, or NULL when the file couldn't be opened.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0 when the text is in the file, otherwise 1.
 */
static int write_text(FILE *stream, const char *text) {
  if (stream == NULL) {
    return 1;
  }
  const int write_status = fputs(text, stream);
  const int close_status = file_close(stream);
  return (write_status != EOF && close_status == 0) ? 0 : 1;
}

/**
 * Runs the four functions that gcc's analyzer reads: what they show it has to be
 * right too.
 *
 * @return int
 *   EXIT_SUCCESS when they wrote and read the file, otherwise EXIT_FAILURE.
 */
int main(void) {
  (void)remove(ANALYZER_FILE);
  FILE *stream = file_create(ANALYZER_FILE);
  const int create_status = write_text(stream, "a new file");
  stream = file_create(ANALYZER_FILE);
  const int second_create_status = write_text(stream, "never written");
  stream = file_overwrite(ANALYZER_FILE);
  const int overwrite_status = write_text(stream, "written anew");
  printf("create %d, create again %d, overwrite %d\n", create_status, second_create_status, overwrite_status);

  stream = file_open(ANALYZER_FILE);
  if (stream == NULL) {
    return EXIT_FAILURE;
  }
  char text[100] = "";
  const char *line = fgets(text, sizeof(text), stream);
  const int close_status = file_close(stream);
  printf("open: %s, close %d\n", (line != NULL) ? line : "nothing", close_status);
  (void)remove(ANALYZER_FILE);
  return EXIT_SUCCESS;
}
