/*
 * aclock - ascii clock for Amdahl UTS on IBM 3270 terminals
 *
 * Copyright (c) 2002 Antoni Sawicki <as@tenoware.com>
 * Version 2.3 (uts-3270); December 2026
 *
 * Compilation: cc aclock-uts.c -o aclock -ltcl -lm
 *
 * UTS has no curses; this writes a raw 3270 data stream
 * to the full-screen device (/dev/tubXXX) of the terminal
 *
 */

#include <stdio.h>
#include <sys/types.h>
#include <sgtty.h>
#include <math.h>
#include <time.h>
#include <tcl/3270.h>

#define M_PI 3.14159265358979323846
#define FontWH_Ratio 2
#define COLS 80
#define LINES 24

char scr[LINES*COLS];
char obuf[LINES*COLS+16];

plot(y, x, c)
int y; int x; char c;
{
	if(y>=0 && y<LINES && x>=0 && x<COLS)
		scr[y*COLS+x]=c;
}

text(y, x, s)
int y; int x; char *s;
{
	while(*s)
		plot(y, x++, *s++);
}

drw_cir(hand_max, sycen, sxcen)
int hand_max; int sycen; int sxcen;
{
	int x,y,r;
	char c;

	for(r=0;r<60;r++){
		x=cos(r*M_PI/180*6)*hand_max*FontWH_Ratio+sxcen;
		y=sin(r*M_PI/180*6)*hand_max+sycen;
		if(r%5==0)
			c='o';
		else
			c='.';
		plot(y,x,c);
	}
}

draw_hand(minute, hlenght, c, sxcen, sycen)
int minute; int hlenght; char c; int sxcen; int sycen;
{
	int x,y,n;
	float r=(minute-15)*(M_PI/180)*6;

	for(n=1; n<hlenght; n++){
		x=cos(r)*n*FontWH_Ratio+sxcen;
		y=sin(r)*n+sycen;
		plot(y,x,c);
	}
}

main(){
	char digital_time[15];
	char *tty, *ttyname(), *p;
	int fd, i, smax, hand_max, sXcen, sYcen;
	time_t t;
	struct tm *ltime, *localtime();

	tty=ttyname(2);
	if(tty==NULL){
		fprintf(stderr, "aclock: not a terminal\n");
		exit(1);
	}
	tty[6]='u';
	tty[7]='b';
	if((fd=open(tty, 2))<0){
		fprintf(stderr, "aclock: can't open %s\n", tty);
		exit(1);
	}
	ioctl(fd, TUBOCMD, EWRITE);

	if(COLS/2<=LINES)
		smax=COLS/2;
	else
		smax=LINES;

	hand_max = (smax/2)-1;

	sXcen = COLS/2;
	sYcen = LINES/2;

	for(;;){
		t=time();
		ltime=localtime(t);

		for(i=0; i<LINES*COLS; i++)
			scr[i]=' ';

		drw_cir(hand_max, sYcen, sXcen);

		draw_hand((ltime->tm_hour*5)+(ltime->tm_min/10), 2*hand_max/3, 'h', sXcen, sYcen);
		draw_hand(ltime->tm_min, hand_max-2, 'm', sXcen, sYcen);
		draw_hand(ltime->tm_sec, hand_max-1, '.', sXcen, sYcen);

		text(sYcen-(3*hand_max/5), sXcen-5, ".:ACLOCK:.");
		sprintf(digital_time, "[%02d:%02d:%02d]", ltime->tm_hour, ltime->tm_min, ltime->tm_sec);
		text(sYcen+(3*hand_max/5), sXcen-5, digital_time);

		p=obuf;
		*p++=tubecc[RESTORE];
		*p++=SBA;
		*p++=tubecc[0];
		*p++=tubecc[0];
		for(i=0; i<LINES*COLS; i++)
			if(scr[i]=='[')
				*p++=0xad;	/* tubotab has no 3270 brackets */
			else if(scr[i]==']')
				*p++=0xbd;
			else
				*p++=tubotab[scr[i]];
		write(fd, obuf, p-obuf);

		sleep(1);
	}
}
