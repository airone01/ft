#ifndef UTILS_H
#define UTILS_H

/**
 * @brief Resolve a relative path based on a reference file path
 *
 * @param base_path Path to the reference file (e.g., .cub file)
 * @param relative_path Relative path to resolve
 * @return char* Resolved path (to free), or NULL on failure
 */
char *resolve_path(const char *base_path, const char *relative_path);

#endif /* UTILS_H */
