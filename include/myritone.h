#ifndef MYRITONE_H
#define MYRITONE_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

#define MYRI_STR_MAX 256
#define MYRI_CHANNEL_SIZE 128
#define MYRI_CHANNEL_COUNT 16
#define MYRI_COLOR_CH 3

/*** absolute frequency mapping data ***/

typedef struct myri_pitch_s // absolute pitch data with equave number baked into the name
{
	double freq; // the absolute frequency of the pitch in hz
	char name[MYRI_STR_MAX]; // absolute pitch name
	uint8_t color[MYRI_COLOR_CH]; // color[0] -> red, color[1] -> green, color[2] -> blue
} myri_pitch_t;

typedef struct myri_tuning_s // how each note in each channel should be tuned/named/colored
{
	char title[MYRI_STR_MAX]; // tuning title
	myri_pitch_t pitches[MYRI_CHANNEL_COUNT][MYRI_CHANNEL_SIZE]; // pitch data
} myri_tuning_t;

/*** relative note data ***/

typedef struct myri_ratio_s
{
	int64_t n;
	uint64_t d;
} myri_ratio_t;

typedef struct myri_note_s // internal note data structure
{ // arbitrary cent values stored as ji = 2/1 and ed = x/1200
	myri_ratio_t ji, ed; // ji for just ratio, ed to logarithmically divide it
	char name[MYRI_STR_MAX]; // note name
	uint8_t color[MYRI_COLOR_CH]; // color[0] -> red, color[1] -> green, color[2] -> blue
} myri_note_t;

typedef struct myri_scale_s // internal scale data structure
{
	char title[MYRI_STR_MAX]; // scale title
	uint8_t starting_note; // default note number that the scale starts on
	uint8_t starting_channel; // default channel number that the scale starts on
	double reference_freq;	// reference frequency
	uint8_t reference_note; // note number that reference frequency is on
	uint8_t reference_channel; // channel number that reference frequency is on
	uint8_t used_notes; // how many notes are used per channel (up to 128)
	uint8_t used_channels; // how many channels are used (up to 16)
	myri_ratio_t equave_ji, equave_ed; // what interval to repeat the scale at
	myri_note_t data[MYRI_CHANNEL_COUNT][MYRI_CHANNEL_SIZE]; // scale note data
	
	myri_tuning_t* tuning; // pointer to tuning structure generated from scale data
} myri_scale_t;

/*** functions ***/

bool myri_read_scale(myri_scale_t* scale) // returns false on failure
{
	FILE* input;
}

/**** old parser code *****

char* myri_trim_beginning(char* str)
{ // trims leading whitespace
	while (isspace((unsigned char)*str))
		++str; // trim first char off by advancing pointer
	return str;
}

void myri_trim_ending(char* str)
{ // trims trailing whitespace from string
	uint8_t new_len = strnlen(str, MYRI_STR_MAX);
	while (new_len > 0 && isspace((unsigned char)str[new_len - 1]))
		--new_len;
	str[new_len] = '\0'; // trim end by changing new ending byte to \0
}

bool myri_comment_check(char* buf, FILE* scale_in)
{ // trims leading whitespace and checks for comments
	char temp_str[MYRI_STR_MAX];
	do { // if leading ! or just whitespace then go to next line
		if (!fgets(buf, MYRI_STR_MAX, scale_in)) {
			printf("File ended earlier than expected\n");
			return false;
		}
		strncpy(temp_str, myri_trim_beginning(buf), MYRI_STR_MAX);
		strncpy(buf, temp_str, MYRI_STR_MAX);
	} while ((buf[0] == '\0') || (buf[0] == '!'));
	return true;
}

char* myri_first_space(char* str)
{
	char* sp = str;
	int16_t i;
	for (i = 0; i <= MYRI_STR_MAX && !isspace((unsigned char)*sp) && *sp != '\0'; ++i)
		++sp; // check for whitespace characters or terminator character to max str len + 1
	if (i == MYRI_STR_MAX || *sp == '\0')
		return NULL;
	return sp;
}

bool myri_get_note_ratios(char* input, myri_ratio_t* ji, myri_ratio_t* ed)
{
	int64_t a;
	uint64_t b, c, d;
	double e;
	int64_t log_e;
	char x;
	char temp_str[MYRI_STR_MAX];
	char* sp = NULL;
	strncpy(temp_str, myri_trim_beginning(input), MYRI_STR_MAX);
	strncpy(input, temp_str, MYRI_STR_MAX);
	sp = myri_first_space(input);
	if (sp)
		sp = '\0'; // trim string to first remaining whitespace character
	if (sscanf(input, "%lu/%lu", &c, &d) == 2) {
		ji->n = c; // JI fraction
		ji->d = d;
		ed->n = 1;
		ed->d = 1;
	} else if (sscanf(input, "%lu\\%lu<%ld/%lu%c", &a, &b, &c, &d, &x) == 5 && x == '>') {
		ji->n = c; // equal division of fraction
		ji->d = d;
		ed->n = a;
		ed->d = b;
	} else if (sscanf(input, "%ld\\%lu", &a, &b) == 2) {
		ji->n = 2; // equal division of octave
		ji->d = 1;
		ed->n = a;
		ed->d = b;
	} else if (sscanf(input, "%ld.%lu", &a, &b) == 2
			|| sscanf(input, ".%lu", &a) == 1
			|| sscanf(input, "-.%lu", &a) == 1) {
		ji->n = 2; // decimal cents
		ji->d = 1;
		sscanf(input, "%lf", &e);
		log_e = ceil(log10(abs(e)));
		if (log_e < 0)
			log_e = 0;
		ed->n = round(e * pow(10, 15 - log_e));
		ed->d = floor(1.2 * pow(10, 18 - log_e)); // 1200 * 10^(15-log_e)
		while (ed->n % 10 == 0 && ed->d % 10 == 0) { // take off any unnecessary zeros
			ed->n /= 10;
			ed->d /= 10;
		}
	} else if (sscanf(input, "%ld%c", &a, &x) == 2 && x == '.') {
		ji->n = 2; // whole cents
		ji->d = 1;
		ed->n = a;
		ed->d = 1200;
	} else if (sscanf(input, "%lu", &c) == 1) {
		ji->n = c; // whole number JI ratio
		ji->d = 1;
		ed->n = 1;
		ed->d = 1;
	} else {
		printf("Invalid note interval format\n");
		return false;
	}
	return true;
}

bool myri_get_rest_of_header(char* buf, myri_scale_t* scale)
{ // buf will already have the relevant data in it
	int32_t used_notes_temp = 0;
	int32_t used_channels_temp = 0;
	char used_notes_str[MYRI_STR_MAX];
	char used_channels_str[MYRI_STR_MAX];
	char equave_str[MYRI_STR_MAX] = "0\\0";
	char temp_str[MYRI_STR_MAX];
	char* delim = NULL;
	strncpy(used_notes_str, buf, MYRI_STR_MAX);
	delim = strchr(used_notes_str, ',');
	if (!delim) { // only number of notes
		myri_trim_ending(used_notes_str);
		strncpy(temp_str, myri_trim_beginning(used_notes_str), MYRI_STR_MAX);
		strncpy(used_notes_str, temp_str, MYRI_STR_MAX);
		used_notes_temp = atoi(used_notes_str);
		if (used_notes_temp < 1 || used_notes_temp > MYRI_CHANNEL_SIZE) {
			printf("Invalid number of notes\n");
			return false;
		}
		used_channels_temp = 1;
	} else { // note count per channel, number of channels, and equave
		strncpy(used_channels_str, delim + 1, MYRI_STR_MAX);
		*delim = '\0';
		delim = strchr(used_channels_str, ',');
		if (!delim) {
			printf("Invalid formatting or missing equave\n");
			return false;
		}
		strncpy(equave_str, delim + 1, MYRI_STR_MAX);
		*delim = '\0';
		delim = strchr(equave_str, '!');
		if (delim)
			*delim = '\0';
		myri_trim_ending(used_notes_str);
		strncpy(temp_str, myri_trim_beginning(used_notes_str), MYRI_STR_MAX);
		strncpy(used_notes_str, temp_str, MYRI_STR_MAX);
		used_notes_temp = atoi(used_notes_str);
		if (used_notes_temp < 1 || used_notes_temp > MYRI_CHANNEL_SIZE) {
			printf("Invalid number of notes\n");
			return false;
		}
		myri_trim_ending(used_channels_str);
		strncpy(temp_str, myri_trim_beginning(used_channels_str), MYRI_STR_MAX);
		strncpy(used_channels_str, temp_str, MYRI_STR_MAX);
		used_channels_temp = atoi(used_channels_str);
		if (used_channels_temp < 1 || used_channels_temp > MYRI_CHANNEL_COUNT) {
			printf("Invalid number of channels\n");
			return false;
		}
		myri_trim_ending(equave_str);
		strncpy(temp_str, myri_trim_beginning(equave_str), MYRI_STR_MAX);
		strncpy(equave_str, temp_str, MYRI_STR_MAX);
	}
	scale->used_notes = (uint8_t)used_notes_temp;
	scale->used_channels = (uint8_t)used_channels_temp;
	if (!myri_get_note_ratios(equave_str, &(scale->equave_ji), &(scale->equave_ed)))
		return false;
	return true;
}

bool myri_get_notes(FILE* input, char* buf, myri_scale_t* scale)
{
	char note[MYRI_STR_MAX], name[MYRI_STR_MAX], color[MYRI_STR_MAX];
	uint8_t ch_ct = scale->used_channels;
	uint8_t nt_ct = scale->used_notes;
	char temp_str[MYRI_STR_MAX];
	char* delim = NULL;
	for (uint8_t ch = 0; ch < ch_ct; ++ch) {
		for (uint8_t nt = 0; nt < nt_ct; ++nt) {
			if (!myri_comment_check(buf, input))
				return false;
			strncpy(note, buf, MYRI_STR_MAX); // copy note interval
			delim = strchr(buf, '"'); // find first double quote for note name
			if (!delim) { // if no note name
				name[0] = '\0'; // default to empty
				delim = strchr(buf, '#'); // find next pound symbol for color
			} else { // if there is a note name
				strncpy(name, delim + 1, MYRI_STR_MAX); // copy note name
				delim = strchr(delim + 1, '"');
				if (!delim) { // if no closing double quote
					printf("Note name should be enclosed in a pair of double quotes\n");
					return false;
				}
				delim = strchr(delim + 1, '#'); // find next pound symbol for color
			}
			if (!delim) { // if no note color
				for (uint8_t i = 0; i < MYRI_COLOR_CH * 2; ++i) // default to white
					color[i] = 'f';
				color[MYRI_COLOR_CH * 2] = '\0';
			} else {
				strncpy(color, delim + 1, MYRI_STR_MAX); // copy note color
			}
			delim = strchr(note, '"'); // prepare note interval string
			if (delim)
				*delim = '\0'; // trim to just before beginning double quote for name
			myri_trim_ending(note);
			strncpy(temp_str, myri_trim_beginning(note), MYRI_STR_MAX);
			strncpy(note, temp_str, MYRI_STR_MAX);
			if (strnlen(name, MYRI_STR_MAX)) { // if string not empty
				delim = strchr(name, '"'); // prepare note name string
				if (!delim) {
					printf("The second double quote for the note name disappeared\n");
					return false;
				}
				*delim = '\0'; // trim to just before ending double quote
				myri_trim_ending(name);
				strncpy(temp_str, myri_trim_beginning(name), MYRI_STR_MAX);
				strncpy(name, temp_str, MYRI_STR_MAX);
			}
			if (!myri_get_note_ratios(note, // add scale note data to note struct
					&(scale->data[ch][nt].ji), &(scale->data[ch][nt].ed))) {
				return false;
			}
			strncpy(scale->data[ch][nt].name, name, MYRI_STR_MAX); // add name
			delim = myri_first_space(color);
			if (delim)
				delim = '\0';
			if (sscanf(color, "%2hhx%2hhx%2hhx",
					&(scale->data[ch][nt].color[0]),
					&(scale->data[ch][nt].color[1]),
					&(scale->data[ch][nt].color[2])) != 3) {
				scale->data[ch][nt].color[0] = 255; // if invalid color format, use white
				scale->data[ch][nt].color[1] = 255;
				scale->data[ch][nt].color[2] = 255;
			}
		}
	}
	return true;
}

myri_scale_t myri_read_scale(FILE* scale_in, bool* success) // bool arg in case of read fail
{
	myri_scale_t null_scale = {
		"", 1, 1, { 0, 0 }, { 0, 0 },
		.data[0][0] = { { 0, 0 }, { 0, 0 }, "", { 255, 255, 255 } }
	};
	myri_scale_t scale;
	char buf[MYRI_STR_MAX];
	if (!myri_comment_check(buf, scale_in))
		return null_scale;
	myri_trim_ending(buf);
	strncpy(scale.title, buf, MYRI_STR_MAX); // get title
	if (!myri_comment_check(buf, scale_in))
		return null_scale;
	if (!myri_get_rest_of_header(buf, &scale)) // get # of notes and channels, and equave
		return null_scale;
	if (!myri_get_notes(scale_in, buf, &scale)) // get notes
		return null_scale;
	return scale;
}

*/

#endif
