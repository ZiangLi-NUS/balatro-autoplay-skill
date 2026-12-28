# Screen positions

Measured on one Mac with Balatro 1.0.1 maximised, in screenshots of 1456 x 819 pixels, game speed 4, English interface. Treat them as starting values.

**Check them first.** On the main menu Play is at (464,655) and Quit at (804,655). If your screenshot has another size, multiply x by width/1456 and y by height/819. If the two buttons are still off, read the positions from a zoom instead of this list.

Contents: [menus](#menus) - [blind select](#blind-select) - [hand](#hand) - [shop](#shop) - [packs](#packs) - [jokers and consumables](#jokers-and-consumables) - [dragging](#dragging) - [waits](#waits)

## Menus

| Where | Position |
|---|---|
| Options (during a run) | (200,662); Main Menu inside it (724,341) |
| Main menu | Play (464,655), Quit (804,655) |
| Play screen | Play button (724,592) to continue a run, (724,614) for a new one; Back (724,671) |
| New run screen | deck arrows (503,309) and (949,309), stake arrows (503,474) and (951,476) |
| Win screen | New Run (1020,436). Endless Mode is the wide button at the bottom: avoid it |
| Game over screen | New Run (900,606) |
| Unlock popup | Continue (727,583) |
| Run Info | (195,558), also in the shop. First tab: hand levels. Blinds tab (654,152): hover the tags at (463,537) and (672,557). Back (727,658) |
| Deck view | (1200,630), close (727,670) |

Changing the deck jumps to that deck's highest unlocked stake, so check the stake before pressing Play.

## Blind select

Select: small (548,286), big (782,286), boss (1014,286). Skip: small (574,582), big (807,602). Hover the tag at (500,602) or (715,602) to read it. Tag packs open by themselves. Director's Cut adds "Reroll Boss" at (255,234).

## Hand

Card centres at y = 548, by number of cards:

| Cards | x |
|---|---|
| 7 | 493 586 683 783 878 978 1077 |
| 8 | 488 570 650 735 815 900 985 1074 |
| 9 | 474 545 617 694 768 838 911 981 1074 |
| 10 | 467 533 599 664 728 792 856 918 986 1070 |
| 11 | 467 528 585 645 704 762 820 880 940 996 1060 |
| 12 | 472 527 578 630 684 734 788 840 892 943 991 1081 |
| 13 | 468 519 564 615 663 710 758 807 854 902 950 997 1074 |

Play (642,666), Discard (922,666), sort by rank (736,682), sort by suit (808,682). Right-click at (700,380) clears the selected hand cards, not a selected joker.

Useful zooms: hand cards [430,440,1130,640], selection and hand name [140,380,1150,640], whole table [140,40,1400,740].

## Shop

Next Round (556,340), Reroll (556,445).

| Item | Click | Then |
|---|---|---|
| 2 cards for sale | x 808 or 930, y 390 | BUY at y 455; BUY & USE (885,358) or (1004,358) |
| 1 card left | (870,390) | BUY (870,455); BUY & USE (945,358) |
| 3 cards (Overstock) | x 751, 867, 986 | BUY at y 455; BUY & USE at x 827, 945, 1062 |
| Voucher | (652,612) | REDEEM (653,681) |
| 2 packs | (876,616), (996,616) | OPEN at y 702 |
| 1 pack | (942,616) | OPEN (942,702) |

## Packs

Click a card at y = 545, then USE or SELECT below it at y = 612. Skip is at (975,685).

| Pack | x |
|---|---|
| Celestial, 3 cards | 640 784 932 |
| Celestial, 5 cards | 518 650 784 922 1060 |
| Standard, 3 cards | 650 783 917 |
| Standard, 5 cards | 524 653 783 915 1044 |
| Buffoon, 2 cards | 715 853 |
| Buffoon, 4 cards | 586 715 845 976 |
| Arcana, 3 cards | 669 784 900 |
| Arcana, 5 cards | 555 669 784 900 1015 |
| Spectral, 2 cards | 726 840 |
| Spectral, 4 cards | 611 726 840 957 |

Arcana and Spectral packs also show a hand at y = 388 (8 cards: 482 560 645 735 808 900 975 1080). Select the target cards first, then the pack card, then USE. Clear a selection there with a right-click at (1250,480).

## Jokers and consumables

Jokers sit at y = 155. x by number of jokers: 5 - 492 604 714 826 936; 6 - 484 575 664 757 845 940. A selected joker shows SELL at its upper right, over the next joker.

Consumables: one at (1138,155) with USE (1218,169) and SELL (1216,113); two at x 1062 and 1214 with USE (1143,167) and (1290,170).

## Dragging

Use separate steps: move to the card, mouse down, move in two to four steps, wait 0.3 to 0.6 seconds, mouse up. A single drag action often fails. A joker dropped between two others takes that place; x = 450 is far left, x = 1020 far right. New jokers appear at the far right.

## Waits

| After | Seconds |
|---|---|
| discard | 5 |
| hand played | 11-14 |
| last hand, before Cash Out at (780,340) | 15 |
| final win | 28-30 |
| Cash Out, before the shop is ready | 10-11 |
| selecting a blind | 12 |
| skipping a blind | 7.5 (17 if the tag opens a pack) |
| opening a pack | 9 (11 for large Arcana and Spectral packs) |
| leaving the shop | 6 |
