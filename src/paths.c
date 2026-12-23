#include <errno.h>
#include <string.h>
#include <allocator.h>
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
 *   The new text, which the caller frees. NULL when the memory is missing, with
 *   ENOMEM in errno.
 */
static char *join_texts(const char *beginning, size_t beginning_length, const char *separator, const char *ending) {
  // The sum fits a size_t: no text in memory is longer than half of it.
  size_t separator_length = strlen(separator);
  size_t ending_length = strlen(ending);
  size_t length = beginning_length + separator_length + ending_length;
  char *text = allocator_allocate(length + 1, sizeof(char));
  if (text == NULL) {
    errno = ENOMEM;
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

/**
 * Joins a folder and a name with exactly one slash.
 *
 * @param const char *folder
 *   The text that begins with the folder.
 * @param size_t folder_length
 *   The number of its characters that are the folder. Slashes at the end don't
 *   matter.
 * @param const char *name
 *   The name; it doesn't begin with a slash.
 *
 * @return char*
 *   The new path, which the caller frees, or NULL when the memory is missing.
 */
static char *join_folder(const char *folder, size_t folder_length, const char *name) {
  // Nothing is left of the folder "/", and the separator brings it back.
  size_t length = folder_length;
  while (length > 0 && folder[length - 1] == '/') {
    length--;
  }
  return join_texts(folder, length, "/", name);
}

/** {@inheritdoc} */
char *file_join_path(const char *folder, const char *name) {
  if (folder == NULL || name == NULL) {
    errno = EINVAL;
    return NULL;
  }
  // The name begins behind its slashes, so the result is inside the folder.
  size_t slash_count = strspn(name, "/");
  const char *inner_name = &name[slash_count];
  // An empty folder is the current one. A slash would make it the folder "/".
  if (folder[0] == '\0') {
    return join_texts("", 0, "", inner_name);
  }
  size_t folder_length = strlen(folder);
  return join_folder(folder, folder_length, inner_name);
}

/** {@inheritdoc} */
char *file_resolve_path(const char *base_file, const char *path) {
  if (base_file == NULL || path == NULL) {
    errno = EINVAL;
    return NULL;
  }
  // Without a folder to add, the result is a copy of the path.
  const char *last_slash = strrchr(base_file, '/');
  if (path[0] == '/' || last_slash == NULL) {
    return join_texts("", 0, "", path);
  }
  // The folder is what stands before the last slash.
  size_t folder_length = (size_t)(last_slash - base_file);
  return join_folder(base_file, folder_length, path);
}

/** {@inheritdoc} */
int file_has_extension(const char *path, const char *extension) {
  if (path == NULL || extension == NULL) {
    return 0;
  }
  size_t path_length = strlen(path);
  size_t extension_length = strlen(extension);
  if (extension_length == 0 || extension_length >= path_length) {
    return 0;
  }
  // The file's name needs a character of its own before the extension.
  const char *ending = path + (path_length - extension_length);
  if (ending[-1] == '/') {
    return 0;
  }
  return (strcmp(ending, extension) == 0) ? 1 : 0;
}
