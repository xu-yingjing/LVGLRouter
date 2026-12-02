/* Self-checking host demo for lvgl_router. It links against the real
   lvgl_router.c and a tiny LVGL object stub, so the whole state machine runs
   without LVGL, a display or hardware. Return value 0 means every check
   passed. */

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "lvgl_router.h"

#define PAGE_COUNT (6U)
#define LAST_PAGE  (PAGE_COUNT - 1U)

static lv_obj_t page_objects[PAGE_COUNT];
static unsigned int page_create_calls[PAGE_COUNT];
static unsigned int page_show_calls[PAGE_COUNT];
static unsigned int page_hide_calls[PAGE_COUNT];
static unsigned int delete_calls;

static char event_log[256];
static size_t event_log_len;

static int failures;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            printf("FAIL line %d: %s\n", __LINE__, #cond);             \
            failures++;                                                \
        }                                                              \
    } while (0)

static void log_event(char kind, unsigned int page)
{
    if ((event_log_len + 2U) < sizeof(event_log)) {
        event_log[event_log_len] = kind;
        event_log_len++;
        event_log[event_log_len] = (char)('0' + (int)page);
        event_log_len++;
        event_log[event_log_len] = '\0';
    }
}

void lv_obj_set_hidden(lv_obj_t *obj, bool en)
{
    obj->hidden = en;
}

void lv_obj_delete(lv_obj_t *obj)
{
    delete_calls++;
    obj->deleted = true;
}

static lv_obj_t *page_create(unsigned int page)
{
    page_create_calls[page]++;
    log_event('C', page);

    page_objects[page].id = (int)page;
    page_objects[page].hidden = true;
    page_objects[page].deleted = false;

    return &page_objects[page];
}

static void page_show(unsigned int page)
{
    page_show_calls[page]++;
    log_event('S', page);
}

static void page_hide(unsigned int page)
{
    page_hide_calls[page]++;
    log_event('H', page);
}

#define DECLARE_PAGE(n, keep)                                                    \
    static lv_obj_t *page##n##_create(lv_obj_t *parent)                          \
    {                                                                            \
        (void)parent;                                                            \
        return page_create((n));                                                 \
    }                                                                            \
    static void page##n##_show(void) { page_show((n)); }                         \
    static void page##n##_hide(void) { page_hide((n)); }                         \
    static const lvgl_router_page_ops_t page##n##_ops = {                        \
        page##n##_create, page##n##_show, page##n##_hide, keep,                  \
    };

DECLARE_PAGE(0, true)
DECLARE_PAGE(1, true)
DECLARE_PAGE(2, true)
DECLARE_PAGE(3, true)
DECLARE_PAGE(4, true)
DECLARE_PAGE(5, false)

static const lvgl_router_page_ops_t *const page_table[PAGE_COUNT] = {
    &page0_ops,
    &page1_ops,
    &page2_ops,
    &page3_ops,
    &page4_ops,
    &page5_ops,
};

static void reset_state(void)
{
    unsigned int i;

    for (i = 0U; i < PAGE_COUNT; i++) {
        page_create_calls[i] = 0U;
        page_show_calls[i] = 0U;
        page_hide_calls[i] = 0U;
        page_objects[i].id = 0;
        page_objects[i].hidden = true;
        page_objects[i].deleted = true;
    }
    delete_calls = 0U;
    event_log_len = 0U;
    event_log[0] = '\0';
}

static int log_is(const char *expected)
{
    return strcmp(event_log, expected) == 0;
}

static void check_init_validation(void)
{
    lvgl_router_t router;
    lv_obj_t parent;
    const lvgl_router_page_ops_t *const missing_entry[PAGE_COUNT] = {
        &page0_ops, &page1_ops, &page2_ops, &page3_ops, &page4_ops, NULL,
    };
    const lvgl_router_page_ops_t no_create_ops = { NULL, NULL, NULL, true };
    const lvgl_router_page_ops_t *const no_create_table[PAGE_COUNT] = {
        &page0_ops, &no_create_ops, &page2_ops, &page3_ops, &page4_ops, &page5_ops,
    };

    reset_state();

    CHECK(lvgl_router_init(NULL, &parent, PAGE_COUNT, page_table, 0U) == LVGL_ROUTER_ERROR);
    CHECK(lvgl_router_init(&router, NULL, PAGE_COUNT, page_table, 0U) == LVGL_ROUTER_ERROR);
    CHECK(lvgl_router_init(&router, &parent, 0U, page_table, 0U) == LVGL_ROUTER_ERROR);
    CHECK(lvgl_router_init(&router, &parent, LVGL_ROUTER_MAX_PAGES + 1U, page_table, 0U) == LVGL_ROUTER_ERROR);
    CHECK(lvgl_router_init(&router, &parent, PAGE_COUNT, NULL, 0U) == LVGL_ROUTER_ERROR);
    CHECK(lvgl_router_init(&router, &parent, PAGE_COUNT, page_table, PAGE_COUNT) == LVGL_ROUTER_ERROR);
    CHECK(lvgl_router_init(&router, &parent, PAGE_COUNT, missing_entry, 0U) == LVGL_ROUTER_ERROR);
    CHECK(lvgl_router_init(&router, &parent, PAGE_COUNT, no_create_table, 0U) == LVGL_ROUTER_ERROR);

    CHECK(page_create_calls[0] == 0U);
    CHECK(event_log_len == 0U);
}

static void check_init_and_navigation(void)
{
    lvgl_router_t router;
    lv_obj_t parent;

    reset_state();

    CHECK(lvgl_router_init(&router, &parent, PAGE_COUNT, page_table, 0U) == LVGL_ROUTER_OK);
    CHECK(log_is("C0S0"));
    CHECK(router.page_count == PAGE_COUNT);
    CHECK(router.current_page == 0U);
    CHECK(router.page_roots[0] == &page_objects[0]);
    CHECK(router.page_roots[1] == NULL);
    CHECK(router.page_roots[LAST_PAGE] == NULL);
    CHECK(router.back_pages_count == 0U);
    CHECK(page_objects[0].hidden == false);
    CHECK(lvgl_router_get_current(&router) == 0U);
    CHECK(lvgl_router_get_current(NULL) == LVGL_ROUTER_MAX_PAGES);

    CHECK(lvgl_router_goto(&router, 1U) == LVGL_ROUTER_OK);
    CHECK(log_is("C0S0C1H0S1"));
    CHECK(router.current_page == 1U);
    CHECK(router.back_pages_count == 1U);
    CHECK(router.back_pages[0] == 0U);
    CHECK(page_objects[0].hidden == true);
    CHECK(page_objects[1].hidden == false);
    CHECK(page_show_calls[0] == 1U);
    CHECK(page_hide_calls[0] == 1U);

    CHECK(lvgl_router_goto(&router, 1U) == LVGL_ROUTER_OK);
    CHECK(log_is("C0S0C1H0S1"));
    CHECK(router.back_pages_count == 1U);

    CHECK(lvgl_router_goto(&router, PAGE_COUNT) == LVGL_ROUTER_ERROR);
    CHECK(router.current_page == 1U);

    CHECK(lvgl_router_goto(&router, 2U) == LVGL_ROUTER_OK);
    CHECK(lvgl_router_goto(&router, 3U) == LVGL_ROUTER_OK);
    CHECK(lvgl_router_goto(&router, 4U) == LVGL_ROUTER_OK);
    CHECK(router.back_pages_count == LVGL_ROUTER_MAX_BACK_PAGES);
    CHECK(router.current_page == 4U);

    CHECK(lvgl_router_goto(&router, 0U) == LVGL_ROUTER_BACK_STACK_FULL);
    CHECK(router.current_page == 4U);
    CHECK(router.back_pages_count == LVGL_ROUTER_MAX_BACK_PAGES);
    CHECK(lvgl_router_goto(&router, 4U) == LVGL_ROUTER_OK);
}

static void check_back_and_lifecycle(void)
{
    lvgl_router_t router;
    lv_obj_t parent;

    reset_state();

    CHECK(lvgl_router_init(&router, &parent, PAGE_COUNT, page_table, 0U) == LVGL_ROUTER_OK);
    CHECK(lvgl_router_goto(&router, 1U) == LVGL_ROUTER_OK);
    CHECK(lvgl_router_goto(&router, LAST_PAGE) == LVGL_ROUTER_OK);
    CHECK(log_is("C0S0C1H0S1C5H1S5"));
    CHECK(router.current_page == LAST_PAGE);
    CHECK(router.back_pages_count == 2U);
    CHECK(page_objects[LAST_PAGE].deleted == false);

    CHECK(lvgl_router_back(&router) == LVGL_ROUTER_OK);
    CHECK(log_is("C0S0C1H0S1C5H1S5H5S1"));
    CHECK(router.current_page == 1U);
    CHECK(router.back_pages_count == 1U);
    CHECK(page_objects[LAST_PAGE].deleted == true);
    CHECK(router.page_roots[LAST_PAGE] == NULL);
    CHECK(delete_calls == 1U);

    CHECK(lvgl_router_back(&router) == LVGL_ROUTER_OK);
    CHECK(router.current_page == 0U);
    CHECK(router.back_pages_count == 0U);
    CHECK(page_objects[1].hidden == true);

    CHECK(lvgl_router_back(&router) == LVGL_ROUTER_BACK_STACK_EMPTY);
    CHECK(router.current_page == 0U);

    CHECK(lvgl_router_goto(&router, LAST_PAGE) == LVGL_ROUTER_OK);
    CHECK(page_create_calls[LAST_PAGE] == 2U);
    CHECK(page_objects[LAST_PAGE].deleted == false);
    CHECK(page_objects[LAST_PAGE].hidden == false);
}

static void check_back_recreates_deleted_page(void)
{
    lvgl_router_t router;
    lv_obj_t parent;

    reset_state();

    CHECK(lvgl_router_init(&router, &parent, PAGE_COUNT, page_table, LAST_PAGE) == LVGL_ROUTER_OK);
    CHECK(lvgl_router_goto(&router, 1U) == LVGL_ROUTER_OK);
    CHECK(log_is("C5S5C1H5S1"));
    CHECK(page_objects[LAST_PAGE].deleted == true);
    CHECK(router.page_roots[LAST_PAGE] == NULL);
    CHECK(router.back_pages[0] == LAST_PAGE);

    CHECK(lvgl_router_back(&router) == LVGL_ROUTER_OK);
    CHECK(log_is("C5S5C1H5S1C5H1S5"));
    CHECK(router.current_page == LAST_PAGE);
    CHECK(page_create_calls[LAST_PAGE] == 2U);
    CHECK(page_objects[LAST_PAGE].deleted == false);
    CHECK(page_objects[LAST_PAGE].hidden == false);
    CHECK(router.back_pages_count == 0U);
}

static void check_reset(void)
{
    lvgl_router_t router;
    lv_obj_t parent;
    unsigned int show_calls;
    unsigned int hide_calls;

    reset_state();

    CHECK(lvgl_router_init(&router, &parent, PAGE_COUNT, page_table, 0U) == LVGL_ROUTER_OK);
    CHECK(lvgl_router_goto(&router, 1U) == LVGL_ROUTER_OK);
    CHECK(lvgl_router_goto(&router, 2U) == LVGL_ROUTER_OK);
    CHECK(router.back_pages_count == 2U);

    CHECK(lvgl_router_reset(&router, 1U) == LVGL_ROUTER_OK);
    CHECK(log_is("C0S0C1H0S1C2H1S2H2S1"));
    CHECK(router.current_page == 1U);
    CHECK(router.back_pages_count == 0U);

    CHECK(lvgl_router_goto(&router, 0U) == LVGL_ROUTER_OK);
    CHECK(router.back_pages_count == 1U);

    show_calls = page_show_calls[0];
    hide_calls = page_hide_calls[0];
    CHECK(lvgl_router_reset(&router, 0U) == LVGL_ROUTER_OK);
    CHECK(router.current_page == 0U);
    CHECK(router.back_pages_count == 0U);
    CHECK(page_show_calls[0] == show_calls);
    CHECK(page_hide_calls[0] == hide_calls);

    CHECK(lvgl_router_reset(&router, PAGE_COUNT) == LVGL_ROUTER_ERROR);
    CHECK(lvgl_router_reset(NULL, 0U) == LVGL_ROUTER_ERROR);
    CHECK(lvgl_router_goto(NULL, 0U) == LVGL_ROUTER_ERROR);
    CHECK(lvgl_router_back(NULL) == LVGL_ROUTER_ERROR);
}

int main(void)
{
    check_init_validation();
    check_init_and_navigation();
    check_back_and_lifecycle();
    check_back_recreates_deleted_page();
    check_reset();

    if (failures != 0) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }

    printf("all checks passed\n");
    return 0;
}
