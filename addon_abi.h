typedef unsigned int u32;
typedef struct {
  void (*print)(const char*);
  void (*println)(const char*);
  void (*read_line)(char*, int);
  u32 (*rng)(void);
  void (*clear)(void);
} tuff_api;
