/* The way into the bank of the view. */
#include <stdint.h>
#include <arch/zxn.h>

#include "rules/rules.h"
#include "view/inside.h"

void *view_entry(void *what)
{
    frame_t *f;

    switch ((uint8_t)(uint16_t)what) {
    case V_PACK:
        things_pack(view_n);
        break;
    case V_START:
        letters_first();
        layers_first();
        break;
    case V_BOSS:
        things_boss(view_n);
        palette_boss(view_n);
        break;
    case V_LEVEL:
        things_first();
        things_none();
        text_at = 0;
        words_set();
        ring_all();
        scenery();
        panel_all();
        panel_new();
        palettes_play();
        palette_boss(g.boss);
        break;
    case V_PASS:
        ring_pass();
        things_pass();
        break;
    case V_FRAME:
        f = queue_next();
        ring_scroll(f, view_n);
        things_draw(f, view_n);
        queue_push();
        break;
    case V_PANEL:
        panel_new();
        break;
    case V_ON:
        layers_play();
        break;
    case V_WORDS:
        words_set();
        break;
    case V_BLACK:
        layers_text();
        text_page = 1;
        map_clear(0, 32);
        break;
    case V_TEXT:
        text_draw(text_at);
        break;
    case V_MORE:
        text_more(text_at);
        break;
    case V_LETTER:
        text_letter(view_n);
        break;
    case V_TITLE:
        scenery_title();
        break;
    case V_TITLE_ON:
        layers_title();
        break;
    case V_ENDING:
        layer_clear(0);
        ending_draw();
        layers_title();
        break;
    }
    return 0;
}
