#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BINARY(B3,B2,B1,B0) (((B3)<<3)|((B2)<<2)|((B1)<<1)|((B0)<<0))
#define MARK_EM   BINARY(0,0,0,0)
#define MARK_IM   BINARY(1,1,1,1)
#define MARK_FBM  BINARY(1,1,1,0)
#define MARK_GM   BINARY(0,0,1,0)
#define MARK_DM   BINARY(1,0,0,1)
#define MARK_FM   BINARY(1,0,1,1)
#define MARK_CM   BINARY(0,0,0,1)
#define MARK_RBM  BINARY(0,1,1,1)

static unsigned T, M, D0, D1, D2;
static unsigned mark, data;
static unsigned checksum;
static unsigned count, final;

struct sig {
   const char *name;
   char id;
   unsigned *data;
   void (*action)(struct sig *sig, unsigned data);
};

static void decode(struct sig *sig, unsigned data);

static void store(struct sig *sig, unsigned data)
{
   *sig->data = data;
}

static struct sig signals[] = {
   { " TT ", 0, &T, decode },
   { " MT ", 0, &M, store },
   { " d0 ", 0, &D0, store },
   { " d1 ", 0, &D1, store },
   { " d2 ", 0, &D2, store }
};

static void variable(char *text)
{
   char *name;
   int i;

   for (i = 0; i < 5; i++) {
      name = strstr(text, signals[i].name);
      if (name == NULL)
         continue;
      signals[i].id = name[-1];
   }
}

static void sum(unsigned data)
{
   data &= 07777;
   checksum += data;
   checksum &= 07777;
}

static unsigned reverse(unsigned data)
{
   int i, bits[] = { 3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8 };
   unsigned x = 0, mask;
   for (i = 0, mask = 1; i < 11; i++, mask <<= 1) {
      if (data & (1 << bits[i]))
         x |= mask;
   }
   return x;
}

static void decode(struct sig *sig, unsigned x)
{
   (void)sig;
   (void)x;

   mark &= 7;
   mark = (mark << 1) | M;
   data &= 0x777;
   data <<= 1;
   data |= D0 | (D1 << 4) | (D2 << 8);
   printf("Line: %u%u%u%u, Mark: %02o, Data: %04o\n",
          M, D0, D1, D2, mark, data);
   switch (mark) {
   case MARK_FBM:
      printf(" => Block number %u (%o)\n", data, data);
      count = 0;
      final = 0;
      break;
   case MARK_GM:
      if (!final)
         printf(" => Guard (%04o)\n", data);
      checksum = 0;
      break;
   case MARK_DM:
      data ^= 07777;
      sum(data);
      printf(" => Data %03o: %04o (checksum %04o)\n", count, data, checksum);
      data ^= 07777;
      count++;
      break;
   case MARK_FM:
      data ^= 07777;
      sum(data);
      printf(" => Final Data %03o: %04o (checksum %04o)\n", count, data, checksum);
      final = 1;
      break;
   case MARK_CM:
      data ^= 07777;
      sum(data);
      if (final)
         printf(" => Checksum %04o -> %04o\n", data, checksum);
      break;
   case MARK_RBM:
      data = reverse(data ^ 07777);
      printf(" => Reverse block number %u (%o)\n", data, data);
      break;
   }
}

static void input(char *text)
{
   unsigned x = text[0] - '0';
   int i;

   for (i = 0; i < 5; i++) {
      if (text[1] != signals[i].id)
         continue;
      signals[i].action(&signals[i], x);
   }
}

static void process(FILE *f)
{
   char text[100];
   if (fgets(text, sizeof text, f) == NULL)
      exit(0);
   if (strncmp(text, "$var ", 5) == 0)
      variable(text);
   else if (text[0] == '0' || text[0] == '1')
      input(text);
}

int main(void)
{
   for (;;)
      process(stdin);
   return 0;
}
