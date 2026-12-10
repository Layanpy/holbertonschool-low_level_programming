#include <stdlib.h>
#include <string.h>
#include "session.h"

/*
 * session_create - creates a new session
 * The session owns its own copy of id and data, so the caller's buffers
 * can be reused or freed right after this call.
 * On any failure, everything allocated so far is freed and NULL is returned.
 */
session_t *session_create(const char *id, unsigned int uid, const unsigned char *data, size_t data_len)
{
	session_t *s;
	size_t id_len;

	if (!id)
		return NULL;
	if (data_len > 0 && !data)
		return NULL;

	s = (session_t *)malloc(sizeof(*s));
	if (!s)
		return NULL;

	/* deep copy of id: the session owns it and frees it in session_destroy */
	id_len = strlen(id) + 1;
	s->id = (char *)malloc(id_len);
	if (!s->id) {
		free(s);
		return NULL;
	}
	memcpy(s->id, id, id_len);

	s->uid = uid;

	if (data_len > 0) {
		s->data = (unsigned char *)malloc(data_len);
		if (!s->data) {
			free(s->id);
			free(s);
			return NULL;
		}
		memcpy(s->data, data, data_len);
		s->data_len = data_len;
	} else {
		s->data = NULL;
		s->data_len = 0;
	}

	return s;
}

/*
 * session_set_data - replaces the data buffer of a session
 * If realloc fails, the old buffer is kept untouched (no leak, no lost data).
 * Return: 1 on success, 0 on failure
 */
int session_set_data(session_t *s, const unsigned char *data, size_t data_len)
{
	unsigned char *tmp;

	if (!s)
		return 0;

	if (data_len == 0) {
		free(s->data);
		s->data = NULL;
		s->data_len = 0;
		return 1;
	}

	if (!data)
		return 0;

	tmp = (unsigned char *)realloc(s->data, data_len);
	if (!tmp)
		return 0;

	s->data = tmp;
	memcpy(s->data, data, data_len);
	s->data_len = data_len;
	return 1;
}

/*
 * session_destroy - frees a session and everything it owns
 */
void session_destroy(session_t *s)
{
	if (!s)
		return;

	free(s->id);
	free(s->data);
	free(s);
}
