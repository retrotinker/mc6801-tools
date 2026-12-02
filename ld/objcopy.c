/*
 * Copyright 2014 John W. Linville <linville@tuxdriver.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation. See README and COPYING for
 * more details.
 */

#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <errno.h>
#include <getopt.h>

#include "x86_aout.h"
#include "srec.h"

#define SREC_LINESIZE	16
#define IHEX_LINESIZE	16
#define CAS_BLOCKSIZE	255
#define CAS_LEADERSIZE	128
#define WAV_HZ		43200

enum output_formats {
	BINARY,		/* raw binary (no header) */
	SREC,		/* Motorola S-record file */
	IHEX,		/* Intel Hex file */
	CAS,		/* Color BASIC CAS file (for both CoCo and Dragon) */
	WAV,		/* Color BASIC cassete WAV file */
};

unsigned int textaddr;		/* where the code goes (-T, or where it was
				   linked) */
unsigned int dataaddr;		/* and the data (-D; or after the code, if it
				   was linked there; or where it was linked) */
int textaddr_set, dataaddr_set;	/* (-T 0 is an address) */
unsigned int textsize;		/* the code's bytes: a_text, but for ld01's
				   padding after it where the data goes */
int oneblock;			/* the data straight after the code (or
				   none) */
unsigned int padoutput;
char *objname;

uint32_t textstart;
uint32_t textend;
uint32_t datastart;

struct {
	char *n_name;
	uint32_t *val;
} searchsyms[] = {
	{
		.n_name = "__btext",
		.val = &textstart,
	},
	{
		.n_name = "__etext",
		.val = &textend,
	},
	{
		.n_name = "__bdata",
		.val = &datastart,
	},
};
#define NUM_SEARCH_SYMS	(sizeof(searchsyms) / sizeof(searchsyms[0]))

static char *progname;

void usage(void)
{
	fprintf(stderr,
		"Usage: %s [-O <output type>] [-n <object name>]\n"
		"\t\t[-T <text address>] [-D <data address>] [-p]\n"
		"\t\tinfile outfile\n", progname);
	exit(EXIT_FAILURE);
}

void fatal(char *str)
{
	fprintf(stderr, "%s: %s\n", progname, str);
	exit(EXIT_FAILURE);
}

void warning(char *str)
{
	fprintf(stderr, "%s: %s\n", progname, str);
}

/*
 * Parse an address like C: 0x (or $) for hex, leading 0 for octal,
 * otherwise decimal.  Anything else, or more than 16 bits, is an error.
 */
unsigned int parse_addr(char *str, char *message)
{
	char *end;
	unsigned long value;
	int base = 0;

	if (*str == '$') {
		str++;
		base = 16;
	}
	errno = 0;
	value = strtoul(str, &end, base);
	if (errno || end == str || *end != '\0' || value > 0xffff)
		fatal(message);
	return value;
}

void match_syms(FILE *ifd, struct exec header)
{
	struct nlist symbol;
	int i;
	int numsyms = header.a_syms / sizeof(struct nlist);
	int numsearchsyms = NUM_SEARCH_SYMS;

	if (fseek(ifd, A_SYMPOS(header), 0) < 0)
		fatal("Cannot seek to start of symbols");

	while (numsearchsyms && numsyms--) {
		if (fread(&symbol, sizeof(symbol), 1, ifd) != 1)
			fatal("Cannot read symbol information!");
		if (symbol.n_sclass == 0)	/* the rest of a long name */
			continue;

		for (i = 0; i < NUM_SEARCH_SYMS; i++) {
			if (!strncmp(symbol.n_name, searchsyms[i].n_name,
				     sizeof(symbol.n_name))) {
				*searchsyms[i].val = be32toh(symbol.n_value);
				numsearchsyms--;
			}
		}
	}
}

void write_file(FILE *ifd, FILE *ofd, unsigned int bsize)
{
	unsigned char buffer[1024];
	unsigned int ssize;

	while (bsize > 0) {
		if (bsize > sizeof(buffer))
			ssize = sizeof(buffer);
		else
			ssize = bsize;

		if ((ssize = fread(buffer, 1, ssize, ifd)) <= 0)
			fatal("Error reading segment from executable");

		if (fwrite(buffer, 1, ssize, ofd) != ssize)
			fatal("Error writing output file");
		bsize -= ssize;
	}
}

/* -p, for the formats of one block (binary, cas, wav): a program whose
   data isn't just after its code (above it, or below) as one image in a
   temporary file, from the lower of their addresses to the end of the
   higher, with zeros between; header and the addresses become those of
   a program of that image's code alone, loaded at its start */
FILE *flatten(FILE *ifd, struct exec *header)
{
	FILE *tfd;
	uint32_t tlo, thi, dlo, dhi, lo, hi, n;

	if (oneblock)
		return ifd;		/* (nothing to fill) */
	tlo = textaddr;
	thi = tlo + textsize;
	dlo = dataaddr;
	dhi = dlo + header->a_data;
	lo = tlo < dlo ? tlo : dlo;
	hi = thi > dhi ? thi : dhi;
	if (hi - lo > 0x10000)
		fatal("The code and the data span more than 64K");

	if ((tfd = tmpfile()) == NULL)
		fatal("Cannot make a temporary file");
	for (n = hi - lo; n > 0; n--)
		if (putc(0, tfd) == EOF)
			fatal("Error writing a temporary file");
	if (fseek(ifd, A_TEXTPOS(*header), 0) < 0 || fseek(tfd, tlo - lo, 0) < 0)
		fatal("Cannot seek to start of text");
	write_file(ifd, tfd, textsize);
	if (fseek(ifd, A_DATAPOS(*header), 0) < 0 || fseek(tfd, dlo - lo, 0) < 0)
		fatal("Cannot seek to start of data");
	write_file(ifd, tfd, header->a_data);
	rewind(tfd);

	header->a_hdrlen = 0;		/* (the image starts the file) */
	header->a_text = textsize = hi - lo;
	header->a_data = 0;
	header->a_flags &= ~A_SEP;
	textaddr = textstart = lo;
	textend = datastart = dataaddr = hi;
	oneblock = 1;
	return tfd;
}

/* the code's bytes, then the data's (one after the other: -p, for code
   and data apart, makes one image of them first) */
void raw_output(FILE *ifd, FILE *ofd, struct exec header)
{
	if (fseek(ifd, A_TEXTPOS(header), 0) < 0)
		fatal("Cannot seek to start of text");

	write_file(ifd, ofd, textsize);

	if (fseek(ifd, A_DATAPOS(header), 0) < 0)
		fatal("Cannot seek to start of data");

	write_file(ifd, ofd, header.a_data);
}

unsigned int write_s1(FILE *ifd, FILE *ofd, unsigned bsize, unsigned address)
{
	unsigned char buffer[SREC_LINESIZE];
	unsigned int ssize, lines = 0;

	while (bsize > 0) {
		if (bsize > sizeof(buffer))
			ssize = sizeof(buffer);
		else
			ssize = bsize;

		if ((ssize = fread(buffer, 1, ssize, ifd)) <= 0)
			fatal("Error reading segment from executable");

		lines += srec_data(ofd, buffer, ssize, address);
		address += ssize;
		bsize -= ssize;
	}
	return lines;
}

void srec_output(FILE *ifd, FILE *ofd, struct exec header)
{
	unsigned int s1count;

	if (!textaddr && !textaddr_set)
		warning("SREC load address is zero (use -T)");

	srec_header(ofd, objname);

	if (fseek(ifd, A_TEXTPOS(header), 0) < 0)
		fatal("Cannot seek to start of text");

	s1count = write_s1(ifd, ofd, textsize, textaddr);

	if (fseek(ifd, A_DATAPOS(header), 0) < 0)
		fatal("Cannot seek to start of data");

	s1count += write_s1(ifd, ofd, header.a_data, dataaddr);

	srec_end(ofd, s1count, header.a_entry);
}

void write_ihex(FILE *ifd, FILE *ofd, unsigned bsize, unsigned address)
{
	unsigned char buffer[IHEX_LINESIZE];
	unsigned int ssize;

	while (bsize > 0) {
		if (bsize > sizeof(buffer))
			ssize = sizeof(buffer);
		else
			ssize = bsize;

		if ((ssize = fread(buffer, 1, ssize, ifd)) <= 0)
			fatal("Error reading segment from executable");

		ihex_data(ofd, buffer, ssize, address);
		address += ssize;
		bsize -= ssize;
	}
}

void ihex_output(FILE *ifd, FILE *ofd, struct exec header)
{

	if (!textaddr && !textaddr_set)
		warning("IHEX load address is zero (use -T)");

	if (fseek(ifd, A_TEXTPOS(header), 0) < 0)
		fatal("Cannot seek to start of text");

	write_ihex(ifd, ofd, textsize, textaddr);

	if (fseek(ifd, A_DATAPOS(header), 0) < 0)
		fatal("Cannot seek to start of data");

	write_ihex(ifd, ofd, header.a_data, dataaddr);

	ihex_end(ofd, header.a_entry);
}

void write_cas(FILE *ifd, FILE *ofd, unsigned bsize)
{
	unsigned char buffer[CAS_BLOCKSIZE];
	unsigned int i;
	unsigned char csum, ssize;

	while (bsize > 0) {
		if (bsize > sizeof(buffer))
			ssize = sizeof(buffer);
		else
			ssize = bsize;

		if ((ssize = fread(buffer, 1, ssize, ifd)) <= 0)
			fatal("Error reading segment from executable");

		fprintf(ofd, "%c%c%c%c", 0x55, 0x3c, 0x01, ssize);
		if (fwrite(buffer, 1, ssize, ofd) != ssize)
			fatal("Error writing cassette data block to outfile");
		csum = 1 + ssize;
		for (i = 0; i < ssize; i++) {
			csum += buffer[i];
		}
		fprintf(ofd, "%c%c", csum, 0x55);

		bsize -= ssize;
	}
}

void cas_output(FILE *ifd, FILE *ofd, struct exec header)
{
	int i, namelen;
	uint8_t csum, blockdata[21];

	if (!textaddr && !textaddr_set)
		warning("Color BASIC executable load address is zero (use -T)");

	if (!oneblock)
		fatal("Color BASIC does not support split text/data (-p fills the gap)");

	blockdata[0] = 0x55;

	for (i = 0; i < CAS_LEADERSIZE; i++)
		fwrite(blockdata, 1, 1, ofd);

	blockdata[1] = 0x3c;
	blockdata[2] = 0;
	blockdata[3] = sizeof(blockdata) - 6;

	namelen = strlen(objname);
	memcpy(&blockdata[4], objname, namelen <= 8 ? namelen : 8);
	if (namelen < 8)
		memset(&blockdata[4+namelen], ' ', 8 - namelen);

	blockdata[12] = 2;
	blockdata[13] = 0;
	blockdata[14] = 0;
	blockdata[15] = (header.a_entry & 0xff00) >> 8;
	blockdata[16] =  header.a_entry & 0x00ff;
	blockdata[17] = (textaddr & 0xff00) >> 8;
	blockdata[18] =  textaddr & 0x00ff;

	csum = 0;
	for (i = 3 ; i < 19; i++)
		csum += blockdata[i];

	blockdata[19] = csum;
	blockdata[20] = 0x55;

	if (fwrite(blockdata, 1, sizeof(blockdata), ofd) != sizeof(blockdata))
		fatal("Error writing Color BASIC name block to outfile");

	for (i = 0; i < CAS_LEADERSIZE; i++)
		fwrite(blockdata, 1, 1, ofd);

	if (fseek(ifd, A_TEXTPOS(header), 0) < 0)
		fatal("Cannot seek to start of text");

	write_cas(ifd, ofd, textsize);

	if (fseek(ifd, A_DATAPOS(header), 0) < 0)
		fatal("Cannot seek to start of data");

	write_cas(ifd, ofd, header.a_data);

	blockdata[2] = 0xff;
	blockdata[3] = 0;
	blockdata[4] = 0xff;
	blockdata[5] = 0x55;

	if (fwrite(blockdata, 1, 6, ofd) != 6)
		fatal("Error writing Color BASIC EOF block to outfile");
}

unsigned int wav_samples = 0;

uint8_t wavhdr[] = {
	0x52, 0x49, 0x46, 0x46, 0x00, 0x00, 0x00, 0x00,
	0x57, 0x41, 0x56, 0x45, 0x66, 0x6d, 0x74, 0x20,
	0x10, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00,
	0xc0, 0xa8, 0x00, 0x00, 0xc0, 0xa8, 0x00, 0x00,
	0x01, 0x00, 0x08, 0x00, 0x64, 0x61, 0x74, 0x61,
	0x00, 0x00, 0x00, 0x00
};

uint8_t wavdat[36] = {
	0x80, 0x90, 0xa8, 0xb8, 0xc8, 0xd8,
	0xe8, 0xf0, 0xf8, 0xf8, 0xf8, 0xf0,
	0xe8, 0xd8, 0xc8, 0xb8, 0xa8, 0x90,
	0x78, 0x68, 0x50, 0x40, 0x30, 0x20,
	0x10, 0x08, 0x00, 0x00, 0x00, 0x08,
	0x10, 0x20, 0x30, 0x40, 0x50, 0x68,
};

void write_wavdat(FILE *ofd, uint8_t val)
{
	int i, j, steps;

	for (i = 0; i < 8; val >>= 1, i++) {
		if (val & 1)
			steps = 2;
		else
			steps = 1;

		for (j = 0; j < sizeof(wavdat); j += steps)
			if (fwrite(&wavdat[j], 1, 1, ofd) != 1)
				fatal("Error writing WAV data to outfile");

		wav_samples += sizeof(wavdat) / steps;
	}
}

void write_wav(FILE *ifd, FILE *ofd, unsigned bsize)
{
	unsigned char buffer[CAS_BLOCKSIZE];
	unsigned int i;
	unsigned char csum, ssize;

	while (bsize > 0) {
		if (bsize > sizeof(buffer))
			ssize = sizeof(buffer);
		else
			ssize = bsize;

		if ((ssize = fread(buffer, 1, ssize, ifd)) <= 0)
			fatal("Error reading segment from executable");

		write_wavdat(ofd, 0x55);
		write_wavdat(ofd, 0x3c);
		write_wavdat(ofd, 0x01);
		write_wavdat(ofd, ssize);
		csum = 1 + ssize;
		for (i = 0; i < ssize; i++) {
			write_wavdat(ofd, buffer[i]);
			csum += buffer[i];
		}
		write_wavdat(ofd, csum);
		write_wavdat(ofd, 0x55);

		bsize -= ssize;
	}
}

void write_wavgap(FILE *ofd)
{
        int i;
        unsigned char c = 0x80;

        for (i = 0; i < WAV_HZ / 2; i++)
                if (fwrite(&c, 1, 1, ofd) != 1)
                        fatal("Error writing WAV data (silence) to outfile");

        wav_samples += WAV_HZ / 2;
}

void wav_output(FILE *ifd, FILE *ofd, struct exec header)
{
	int i, namelen;
	uint8_t csum, blockdata[21];

	if (!textaddr && !textaddr_set)
		warning("Color BASIC executable load address is zero (use -T)");

	if (!oneblock)
		fatal("Color BASIC does not support split text/data (-p fills the gap)");

	if (fwrite(wavhdr, 1, sizeof(wavhdr), ofd) != sizeof(wavhdr))
		fatal("Error writing WAV header to outfile");

	write_wavgap(ofd);

	for (i = 0; i < CAS_LEADERSIZE; i++)
		write_wavdat(ofd, 0x55);

	blockdata[0] = 0x55;
	blockdata[1] = 0x3c;
	blockdata[2] = 0;
	blockdata[3] = sizeof(blockdata) - 6;

	namelen = strlen(objname);
	memcpy(&blockdata[4], objname, namelen <= 8 ? namelen : 8);
	if (namelen < 8)
		memset(&blockdata[4+namelen], ' ', 8 - namelen);

	blockdata[12] = 2;
	blockdata[13] = 0;
	blockdata[14] = 0;
	blockdata[15] = (header.a_entry & 0xff00) >> 8;
	blockdata[16] =  header.a_entry & 0x00ff;
	blockdata[17] = (textaddr & 0xff00) >> 8;
	blockdata[18] =  textaddr & 0x00ff;

	csum = 0;
	for (i = 3 ; i < 19; i++)
		csum += blockdata[i];

	blockdata[19] = csum;
	blockdata[20] = 0x55;

	for (i = 0; i < sizeof(blockdata); i++)
		write_wavdat(ofd, blockdata[i]);

	write_wavgap(ofd);

	for (i = 0; i < CAS_LEADERSIZE; i++)
		write_wavdat(ofd, 0x55);

	if (fseek(ifd, A_TEXTPOS(header), 0) < 0)
		fatal("Cannot seek to start of text");

	write_wav(ifd, ofd, textsize);

	if (fseek(ifd, A_DATAPOS(header), 0) < 0)
		fatal("Cannot seek to start of data");

	write_wav(ifd, ofd, header.a_data);

	blockdata[2] = 0xff;
	blockdata[3] = 0;
	blockdata[4] = 0xff;
	blockdata[5] = 0x55;

	for (i = 0; i < 6; i++)
		write_wavdat(ofd, blockdata[i]);

	if (fseek(ofd, 40, 0) < 0)
		fatal("Cannot seek to start of WAV data in outfile");

	blockdata[0] =  (wav_samples        & 0xff);
	blockdata[1] = ((wav_samples >> 8)  & 0xff);
	blockdata[2] = ((wav_samples >> 16) & 0xff);
	blockdata[3] = ((wav_samples >> 24) & 0xff);

	if (fwrite(blockdata, 1, 4, ofd) != 4)
		fatal("Error writing size info to WAV header in outfile");

	wav_samples += 36;

	if (fseek(ofd, 4, 0) < 0)
		fatal("Cannot seek to start of WAV data in outfile");

	blockdata[0] =  (wav_samples        & 0xff);
	blockdata[1] = ((wav_samples >> 8)  & 0xff);
	blockdata[2] = ((wav_samples >> 16) & 0xff);
	blockdata[3] = ((wav_samples >> 24) & 0xff);

	if (fwrite(blockdata, 1, 4, ofd) != 4)
		fatal("Error writing size info to WAV header in outfile");
}

int main(int argc, char *argv[])
{
	FILE *ifd, *ofd;
	int i, opt;
	struct exec header;
	enum output_formats outform = BINARY;

	progname = argv[0];
	while ((opt = getopt(argc, argv, "O:T:D:n:p")) != -1) {
		switch(opt) {
		case 'O':
			if (!strncmp(optarg, "binary", 3))
				outform = BINARY;
			else if (!strncmp(optarg, "srec", 3))
				outform = SREC;
			else if (!strncmp(optarg, "ihex", 3))
				outform = IHEX;
			else if (!strncmp(optarg, "cas", 3)
				 || !strncmp(optarg, "c10", 3))	/* MC-10 name */
				outform = CAS;
			else if (!strncmp(optarg, "wav", 3))
				outform = WAV;
			else
				fatal("Unknown output format!\n");
			break;
		case 'T':
			textaddr = parse_addr(optarg, "Bad text address value");
			textaddr_set = 1;
			break;
		case 'D':
			dataaddr = parse_addr(optarg, "Bad data address value");
			dataaddr_set = 1;
			break;
		case 'n':
			objname = optarg;
			break;
		case 'p':
			padoutput = 1;
			break;
		default:
			usage();
			exit(EXIT_FAILURE);
		}
	}

	if (optind > argc - 2) {
		usage();
		exit(EXIT_FAILURE);
	}

	ifd = fopen(argv[optind], "r");
	if (ifd == 0)
		fatal("Cannot open input file");

	if (fread(&header, A_MINHDR, 1, ifd) != 1)
		fatal("Incomplete executable header");

	if (BADMAG(header))
		fatal("Input file has bad magic number");

	exec_header_adjust(&header);

	match_syms(ifd, header);

	ofd = fopen(argv[optind + 1], "w");
	if (ofd == 0)
		fatal("Cannot open output file");

	if (!objname) {
		/* (the output file's name, without its directory) */
		objname = strrchr(argv[optind + 1], '/');
		objname = objname ? objname + 1 : argv[optind + 1];
		for (i = 0; i < strlen(objname); i++)
			objname[i] = toupper(objname[i]);
	}

	/* where the code and the data go: the code's bytes are a_text, but
	   for ld01's padding after it (to 16, with -d) where the data was
	   linked (the padding is zeros); the data follows the code (it was
	   linked there, or isn't apart), or is where it was linked, or at -D */
	textsize = header.a_text;
	if ((header.a_flags & A_SEP) && header.a_data &&
	    datastart >= textstart && datastart < textstart + header.a_text) {
		if (datastart < textend)
			fatal("The code and the data overlap");
		textsize = datastart - textstart;
	}
	if (!textaddr_set)
		textaddr = textstart;
	if (!dataaddr_set) {
		if (!(header.a_flags & A_SEP) ||
		    datastart == textstart + textsize)
			dataaddr = textaddr + textsize;	/* (moved with it) */
		else
			dataaddr = datastart;
	}
	oneblock = header.a_data == 0 || dataaddr == textaddr + textsize;
	if ((unsigned long)textaddr + textsize > 0x10000 ||
	    (unsigned long)dataaddr + header.a_data > 0x10000)
		fatal("The code or the data goes past $FFFF");
	if (!oneblock && dataaddr < textaddr + textsize &&
	    textaddr < dataaddr + header.a_data)
		fatal("The code and the data overlap");

	/* -p: one image, for a format of one block */
	if (padoutput && !oneblock &&
	    (outform == BINARY || outform == CAS || outform == WAV))
		ifd = flatten(ifd, &header);

	switch(outform) {
	case BINARY:
		raw_output(ifd, ofd, header);
		break;
	case SREC:
		srec_output(ifd, ofd, header);
		break;
	case IHEX:
		ihex_output(ifd, ofd, header);
		break;
	case CAS:
		cas_output(ifd, ofd, header);
		break;
	case WAV:
		wav_output(ifd, ofd, header);
		break;
	default:
		fatal("Unknown output format");
	};

	fclose(ifd);
	fclose(ofd);

	exit(EXIT_SUCCESS);
}
