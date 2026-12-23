#include <stdlib.h>
#include <string.h>
#include "../include/filehelper.h"

/**
 * Joins the beginning of a text, a separator and another text in a new block.
 *
 * @param const char *beginning
 *   The first text.
 * @param size_t beginning_length
 *   The number of its characters to take.
 * @param const char *separator
 *   What stands between the two; it can be empty.
 * @param const char *ending
 *   The last text.
 *
 * @return char*
 *   The new text, which the caller frees, or NULL when the memory is missing.
 */
static char *join_texts(const char *beginning, size_t beginning_length, const char *separator, const char *ending) {
  // The sum fits a size_t: no text in memory is longer than half of it.
  size_t separator_length = strlen(separator);
  size_t ending_length = strlen(ending);
  size_t length = beginning_length + separator_length + ending_length;
  char *text = malloc(length + 1);
  if (text == NULL) {
    return NULL;
  }
  char *position = text;
  memcpy(position, beginning, beginning_length);
  position += beginning_length;
  memcpy(position, separator, separator_length);
  position += separator_length;
  // The last copy takes the closing NUL too.
  memcpy(position, ending, ending_length + 1);
  return text;
}

/** {@inheritdoc} */
char *file_resolve_path(const char *base_file, const char *path) {
  if (base_file == NULL || path == NULL) {
    return NULL;
  }
  // Without a folder to add, the result is a copy of the path.
  const char *last_slash = strrchr(base_file, '/');
  if (path[0] == '/' || last_slash == NULL) {
    return join_texts("", 0, "", path);
  }
  // The folder ends before the slashes in front of the file's name. Nothing is
  // left of the folder "/", and the separator brings it back.
  size_t folder_length = (size_t)(last_slash - base_file);
  while (folder_length > 0 && base_file[folder_length - 1] == '/') {
    folder_length--;
  }
  return join_texts(base_file, folder_length, "/", path);
}
