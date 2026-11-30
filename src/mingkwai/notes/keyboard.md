# Keyboard 

Clean keyboard:

![svg](assets/Keyboard.svg)

From atelier-anchor:

![kbd](assets/atelier-kb.png)

## Notation

Standard convention is `y-x` where `y` is row and `x` is column.

Top section has 3 rows of 12 (36): 1-1 to 3-12

Bottom section has 2 rows of 14 (28): 4-1 to 5-14

## Mechanism

Need to be able to map this to characters

idea: we overload the keyboard to have two sets (first, last), and we have an
active mode, and a alt mode.

i.e. 

```
 K1  K2
[  ]
```

Suppose Q is mapped to 1-1 and 4-1. Right now K1 is selected, which means we
type from the top row, i.e. if we type Q, then it goes t 1-1. We then make K2 active.

```
 K1   K2
 1-1 [  ]
```

Q maps now to 乀 4-1, so typing Q selects 4-1

```
 K1   K2
 1-1 [4-1]
```

K2 **remains active** so if we type another letter it replaces it.

Holding [ALT] switches the active slot to the other slot, so another letter can
be typed.

Pressing [ESC] clears both slots and resets the entry

> NOTE: It seems like 亻1-7 is the default active K1 if K2 is pressed
>       in isolation?

Numbers 1-8 are always available as 1-8

Space: does nothing right now, maybe it just maps to down arrow?



## Representation

Each keyboard key represents one key from the top and one key from the bottom


Top Row:

```
Q q w e r t y u i o p P
A a s d f g h j k l L K
X Z z x c v b n m M N B
```

Bottom row:

```
W Q q w e r t y u i o p P O
S A a s d f g h j k l L K J
```


## Possible Issues with scraped data

Uses font features: 

```
line  top   bottom  slot  skew   text  feature
1336  1-6   4-10    3     NONE   仝    ss19
1337  1-6   4-10    4     NONE   仝    ss20
2702  2-12  4-5     6     NONE   囹    ss01
2779  2-11  4-14    4     RIGHT  臽    ss01
2895  2-11  5-7     1     NONE   免    ss01
2896  2-11  5-7     2     RIGHT  免    ss01
2897  2-11  5-7     3     NONE   兔    ss01
2898  2-11  5-7     4     RIGHT  兔    ss01
3218  2-9   4-14    1     NONE   函    ss01
3219  2-9   4-14    2     RIGHT  函    ss01
3280  2-9   5-11    8     RIGHT  亟    ss01
3288  2-9   4-10    8     NONE   亟    ss01
3327  2-9   5-8     7     NONE   憨    ss01
3375  2-9   5-5     3     NONE   喬    ss01
3376  2-9   5-5     4     RIGHT  喬    ss01
3382  2-9   4-4     2     NONE   敢    ss01
3392  2-9   5-4     4     RIGHT  敢    ss01
4134  2-5   5-12    4     RIGHT  褱    ss01
4244  2-5   4-5     6     NONE   燾    ss01
4263  2-5   5-4     1     NONE   鴇    ss01
4511  2-4   5-3     7     RIGHT  疌    ss01
4801  2-2   5-10    2     NONE   每    nalt
4816  2-2   5-9     1     NONE   …     ss01
6010  3-9   4-2     1     NONE   負    ss01
6710  3-5   5-14    3     NONE   ?     ss01
6711  3-5   5-14    4     NONE   !     ss01
```

Part characters that aren't in unicode:

```
line  top   bottom  slot  skew   text  wiki
3369  2-9   4-5     5     RIGHT  槱    ⿱酉灬
5363  3-12  5-2     4     RIGHT  牖    ⿸戶甫
6617  3-6   4-6     6     RIGHT  灋    ⿸廌去
```
