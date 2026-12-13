/* SUTS-003 Phase 4 — complete Gregorian Dates runtime. Freestanding C99. */

#include "suts/suts_sldf_dates.h"
#include "suts/suts_sldf_core.h"
#include "generated/suts_sldf_dates_data.h"

#define DT_INDEX_EMPTY ((uint16_t)0xFFFFu)
#define DT_TAG_BUF 64u

/* ── output helpers ────────────────────────────────────────────────── */

static int dt_streq(const char* a, const char* b)
{
    size_t i = 0u;
    if (!a || !b) return 0;
    while (a[i] && b[i]) { if (a[i] != b[i]) return 0; i++; }
    return a[i] == b[i];
}

static int dt_strcmp(const char* a, const char* b)
{
    size_t i = 0u;
    if (!a || !b) return a ? 1 : (b ? -1 : 0);
    while (a[i] && b[i] && a[i] == b[i]) i++;
    return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}

static int dt_emit(sucs_ex_char_t* out, size_t cap, size_t* pos,
                   sucs_ex_char_t cp)
{
    if (!out || !pos || !cap || *pos + 1u >= cap) return 0;
    out[(*pos)++] = cp; return 1;
}

static int dt_emit_ascii(sucs_ex_char_t* out, size_t cap, size_t* pos,
                         const char* s)
{
    int ok = 1;
    if (!s) return ok;
    while (*s) ok &= dt_emit(out, cap, pos, (sucs_ex_char_t)(unsigned char)*s++);
    return ok;
}

/* Emit read-only generated UTF-8 without converting to host UTF-8. */
static int dt_emit_utf8(sucs_ex_char_t* out, size_t cap, size_t* pos,
                        const char* s)
{
    size_t i = 0u;
    int ok = 1;
    if (!s) return ok;
    while (s[i]) {
        unsigned char c = (unsigned char)s[i];
        sucs_ex_char_t cp = c;
        if (c < 0x80u) { ok &= dt_emit(out,cap,pos,cp); i++; continue; }
        if (c >= 0xC2u && c <= 0xDFu && s[i+1]) {
            cp = (sucs_ex_char_t)(((unsigned)(c & 0x1Fu) << 6u) |
                                  ((unsigned)(unsigned char)s[i+1] & 0x3Fu));
            i += 2u;
        } else if (c >= 0xE0u && c <= 0xEFu && s[i+1] && s[i+2]) {
            cp = (sucs_ex_char_t)(((unsigned)(c & 0x0Fu) << 12u) |
                                  (((unsigned)(unsigned char)s[i+1] & 0x3Fu) << 6u) |
                                  ((unsigned)(unsigned char)s[i+2] & 0x3Fu));
            i += 3u;
        } else if (c >= 0xF0u && c <= 0xF4u && s[i+1] && s[i+2] && s[i+3]) {
            cp = (sucs_ex_char_t)(((unsigned)(c & 0x07u) << 18u) |
                                  (((unsigned)(unsigned char)s[i+1] & 0x3Fu) << 12u) |
                                  (((unsigned)(unsigned char)s[i+2] & 0x3Fu) << 6u) |
                                  ((unsigned)(unsigned char)s[i+3] & 0x3Fu));
            i += 4u;
        } else { ok &= dt_emit(out,cap,pos,cp); i++; continue; }
        ok &= dt_emit(out,cap,pos,cp);
    }
    return ok;
}

/* Pattern UTF-8 scanner. Returns byte count for one codepoint or 1. */
static size_t dt_utf8_len(const char* p)
{
    unsigned char c = (unsigned char)p[0];
    if (c < 0x80u) return 1u;
    if (c >= 0xC2u && c <= 0xDFu && p[1]) return 2u;
    if (c >= 0xE0u && c <= 0xEFu && p[1] && p[2]) return 3u;
    if (c >= 0xF0u && c <= 0xF4u && p[1] && p[2] && p[3]) return 4u;
    return 1u;
}

static size_t dt_utf8_emit(sucs_ex_char_t* out, size_t cap, size_t* pos,
                           const char* p, size_t n, int* ok)
{
    /* Reuse renderer by requiring generated/literal pattern pieces to be
     * emitted as a NUL-terminated slice copy. We render one byte only for
     * ASCII; non-ASCII pattern literals are copied in complete sequences. */
    if (n == 1u) *ok &= dt_emit(out,cap,pos,(sucs_ex_char_t)(unsigned char)p[0]);
    else {
        /* `dt_emit_utf8` reads until NUL, so render a valid generated pattern
         * literal only through explicit UTF-8 decoding. */
        unsigned char c = (unsigned char)p[0];
        sucs_ex_char_t cp = 0;
        if (n == 2u) cp = (sucs_ex_char_t)(((unsigned)(c & 0x1Fu) << 6u) |
                         ((unsigned)(unsigned char)p[1] & 0x3Fu));
        else if (n == 3u) cp = (sucs_ex_char_t)(((unsigned)(c & 0x0Fu) << 12u) |
                         (((unsigned)(unsigned char)p[1] & 0x3Fu) << 6u) |
                         ((unsigned)(unsigned char)p[2] & 0x3Fu));
        else if (n == 4u) cp = (sucs_ex_char_t)(((unsigned)(c & 0x07u) << 18u) |
                         (((unsigned)(unsigned char)p[1] & 0x3Fu) << 12u) |
                         (((unsigned)(unsigned char)p[2] & 0x3Fu) << 6u) |
                         ((unsigned)(unsigned char)p[3] & 0x3Fu));
        *ok &= dt_emit(out,cap,pos,cp);
    }
    return n;
}

/* Emit a complete UTF-8 sequence of `n` bytes. */
static int dt_emit_utf8_slice(sucs_ex_char_t* out,size_t cap,size_t* pos,
                              const char* p,size_t n)
{
    int ok=1; (void)dt_utf8_emit(out,cap,pos,p,n,&ok); return ok;
}

static int dt_emit_int(sucs_ex_char_t* out, size_t cap, size_t* pos,
                       long long value, size_t min_width)
{
    char rev[32]; size_t n = 0u, emitted = 0u, pad;
    unsigned long long mag;
    int negative = value < 0, ok = 1;
    mag = negative ? (unsigned long long)(-(value + 1LL)) + 1ull :
                     (unsigned long long)value;
    if (!mag) rev[n++] = '0';
    while (mag && n < sizeof(rev)) {
        rev[n++] = (char)('0' + (int)(mag % 10ull)); mag /= 10ull;
    }
    if (negative) ok &= dt_emit(out,cap,pos,(sucs_ex_char_t)'-');
    pad = min_width > n ? min_width - n : 0u;
    while (pad--) { ok &= dt_emit(out,cap,pos,(sucs_ex_char_t)'0'); emitted++; }
    while (n) { ok &= dt_emit(out,cap,pos,(sucs_ex_char_t)(unsigned char)rev[--n]); emitted++; }
    (void)emitted;
    return ok;
}

/* ── registry / inheritance ────────────────────────────────────────── */

static uint32_t dt_hash(const char* s)
{
    uint32_t h = SUTS_SLDF_FNV_OFFSET_BASIS;
    while (s && *s) { h ^= (uint8_t)*s++; h *= SUTS_SLDF_FNV_PRIME; }
    return h;
}

static const sldf_date_record_t* dt_probe(const char* tag)
{
    const sldf_dates_generated_t* g = &suts_sldf_dates_generated;
    uint32_t mask,h,start;
    if (!tag || !g->records || !g->index || !g->index_size) return NULL;
    if ((g->index_size & (g->index_size - 1u)) != 0u) return NULL;
    mask = (uint32_t)(g->index_size - 1u); h = dt_hash(tag) & mask; start = h;
    for (;;) {
        uint16_t v = g->index[h];
        if (v == DT_INDEX_EMPTY) return NULL;
        if ((size_t)v < g->record_count && dt_streq(g->records[v].tag,tag))
            return &g->records[v];
        h = (h + 1u) & mask; if (h == start) return NULL;
    }
}

static const sldf_locale_record_t* dt_core_anchor(const char* locale)
{
    const sldf_locale_record_t* core; sldf_locale_id_t id; char buf[DT_TAG_BUF];
    if (!locale) return NULL;
    core = sldf_locale_lookup(locale); if (core) return core;
    if (sldf_locale_id_parse(locale,&id) != SUTS_SLDF_OK) return NULL;
    while (!id.is_root) {
        if (id.variant_count) { id.variant_count--; id.variants[id.variant_count][0]='\0'; }
        else if (id.territory[0]) id.territory[0]='\0';
        else if (id.script[0]) id.script[0]='\0';
        else { id.language[0]='\0'; id.is_root=1u; }
        if (sldf_locale_id_format(&id,buf,sizeof(buf)) != SUTS_SLDF_OK) return NULL;
        core=sldf_locale_lookup(buf); if (core) return core;
    }
    return sldf_locale_lookup("root");
}

const char* sldf_dates_version_string(void){return "1.0.0";}
const char* sldf_dates_data_version(void){return suts_sldf_dates_generated.data_version;}
const char* sldf_dates_schema_version(void){return suts_sldf_dates_generated.schema_version;}
size_t sldf_dates_registry_count(void){return suts_sldf_dates_generated.record_count;}

const sldf_date_record_t* sldf_dates_record_at(size_t i)
{
    if (i >= suts_sldf_dates_generated.record_count || !suts_sldf_dates_generated.records) return NULL;
    return &suts_sldf_dates_generated.records[i];
}

const sldf_date_record_t* sldf_dates_record(const char* tag)
{
    const sldf_locale_record_t* core = sldf_locale_lookup(tag);
    return core && core->tag ? dt_probe(core->tag) : NULL;
}

typedef int (*dt_record_pred_t)(const sldf_date_record_t* r,const void* ctx);

/* Slot inheritance scans matching arrays by caller. */
enum { NAME_MONTHS=0, NAME_WEEKDAYS=1, NAME_QUARTERS=2 };

typedef struct { int kind; size_t index; sldf_date_name_width_t width; } name_ctx_t;

static const char* dt_width_get(const sldf_date_name_set_t* set,int width)
{
    if (!set) return NULL;
    if (width == SUTS_SLDF_DATE_NAME_NARROW) return set->narrow;
    if (width == SUTS_SLDF_DATE_NAME_ABBREVIATED) return set->abbreviated;
    return set->wide;
}

static const sldf_date_name_set_t* dt_name_array_for(
    const sldf_date_record_t* r,int kind,int standalone,size_t* count)
{
    if (kind==NAME_MONTHS) {*count=12u;return standalone?r->months_standalone:r->months;}
    if (kind==NAME_WEEKDAYS) {*count=7u;return standalone?r->weekdays_standalone:r->weekdays;}
    *count=4u; return standalone?r->quarters_standalone:r->quarters;
}

static const char* dt_name_form(const char* locale,int kind,size_t index,
                                sldf_date_name_width_t width,int standalone)
{
    const sldf_locale_record_t* core;
    if(width >= SUTS_SLDF_DATE_NAME_WIDTH_COUNT)return NULL;
    /* CLDR `stand-alone` aliases/truncation can fall back to `format`. */
    core=dt_core_anchor(locale);
    while (core) {
        const sldf_date_record_t* r=dt_probe(core->tag); size_t count=0u;
        const sldf_date_name_set_t* arr=r?dt_name_array_for(r,kind,standalone,&count):NULL;
        if(arr && index < count){const char* s=dt_width_get(&arr[index],(int)width);if(s)return s;}
        if(standalone && r){
            /* CLDR `stand-alone` alias (`↑↑↑`) / truncation resolves to
             * `format` at this locale before inheriting stand-alone names
             * from a parent. */
            const sldf_date_name_set_t* format_arr=dt_name_array_for(r,kind,0,&count);
            if(format_arr && index < count){const char* s=dt_width_get(&format_arr[index],(int)width);if(s)return s;}
        }
        core=sldf_locale_parent_record(core);
    }
    return NULL;
}

const char* sldf_dates_month_name(const char* locale,size_t month_index,
                                  sldf_date_name_width_t width)
{
    if(month_index>=12u)return NULL;
    return dt_name_form(locale,NAME_MONTHS,month_index,width,0);
}

const char* sldf_dates_month_name_standalone(const char* locale,size_t month_index,
                                             sldf_date_name_width_t width)
{
    if(month_index>=12u)return NULL;
    return dt_name_form(locale,NAME_MONTHS,month_index,width,1);
}

const char* sldf_dates_weekday_name(const char* locale,size_t weekday,
                                    sldf_date_name_width_t width)
{
    if(weekday>=7u)return NULL;
    return dt_name_form(locale,NAME_WEEKDAYS,weekday,width,0);
}

const char* sldf_dates_weekday_name_standalone(const char* locale,size_t weekday,
                                               sldf_date_name_width_t width)
{
    if(weekday>=7u)return NULL;
    return dt_name_form(locale,NAME_WEEKDAYS,weekday,width,1);
}

const char* sldf_dates_quarter_name(const char* locale,size_t quarter_index,
                                    sldf_date_name_width_t width)
{
    if(quarter_index>=4u)return NULL;
    return dt_name_form(locale,NAME_QUARTERS,quarter_index,width,0);
}

const char* sldf_dates_quarter_name_standalone(const char* locale,size_t quarter_index,
                                               sldf_date_name_width_t width)
{
    if(quarter_index>=4u)return NULL;
    return dt_name_form(locale,NAME_QUARTERS,quarter_index,width,1);
}

/* Field accessors for inherited string facets. */
typedef const char* (*dt_string_get_t)(const sldf_date_record_t* r);
static const char* get_am(const sldf_date_record_t* r){return r->am;}
static const char* get_pm(const sldf_date_record_t* r){return r->pm;}
static const char* get_era_bce(const sldf_date_record_t* r){return r->era_bce;}
static const char* get_era_ce(const sldf_date_record_t* r){return r->era_ce;}
static const char* get_era_bce_wide(const sldf_date_record_t* r){return r->era_bce_wide;}
static const char* get_era_ce_wide(const sldf_date_record_t* r){return r->era_ce_wide;}
static const char* get_era_bce_narrow(const sldf_date_record_t* r){return r->era_bce_narrow;}
static const char* get_era_ce_narrow(const sldf_date_record_t* r){return r->era_ce_narrow;}
static const char* get_day_midnight(const sldf_date_record_t* r){return r->day_midnight;}
static const char* get_day_noon(const sldf_date_record_t* r){return r->day_noon;}
static const char* get_day_morning(const sldf_date_record_t* r){return r->day_morning;}
static const char* get_day_afternoon(const sldf_date_record_t* r){return r->day_afternoon;}
static const char* get_day_evening(const sldf_date_record_t* r){return r->day_evening;}
static const char* get_day_night(const sldf_date_record_t* r){return r->day_night;}
static const char* get_date_full(const sldf_date_record_t* r){return r->date_full;}
static const char* get_date_long(const sldf_date_record_t* r){return r->date_long;}
static const char* get_date_medium(const sldf_date_record_t* r){return r->date_medium;}
static const char* get_date_short(const sldf_date_record_t* r){return r->date_short;}
static const char* get_time_full(const sldf_date_record_t* r){return r->time_full;}
static const char* get_time_long(const sldf_date_record_t* r){return r->time_long;}
static const char* get_time_medium(const sldf_date_record_t* r){return r->time_medium;}
static const char* get_time_short(const sldf_date_record_t* r){return r->time_short;}
static const char* get_datetime_full(const sldf_date_record_t* r){return r->datetime_full;}
static const char* get_datetime_long(const sldf_date_record_t* r){return r->datetime_long;}
static const char* get_datetime_medium(const sldf_date_record_t* r){return r->datetime_medium;}
static const char* get_datetime_short(const sldf_date_record_t* r){return r->datetime_short;}

static const char* dt_inherited_string(const char* locale,dt_string_get_t get)
{
    const sldf_locale_record_t* core=dt_core_anchor(locale);
    while (core) { const sldf_date_record_t* r=dt_probe(core->tag); const char* s; if(r&&(s=get(r))) return s; core=sldf_locale_parent_record(core); }
    return NULL;
}

const char* sldf_dates_am(const char* locale){return dt_inherited_string(locale,get_am);}
const char* sldf_dates_pm(const char* locale){return dt_inherited_string(locale,get_pm);}
const char* sldf_dates_era_bce(const char* locale){return dt_inherited_string(locale,get_era_bce);}
const char* sldf_dates_era_ce(const char* locale){return dt_inherited_string(locale,get_era_ce);}
const char* sldf_dates_era_bc(const char* locale){return sldf_dates_era_bce(locale);}
const char* sldf_dates_era_ad(const char* locale){return sldf_dates_era_ce(locale);}
const char* sldf_dates_era_bce_abbreviated(const char* locale){return sldf_dates_era_bce(locale);}
const char* sldf_dates_era_ce_abbreviated(const char* locale){return sldf_dates_era_ce(locale);}

const char* sldf_dates_era_bce_wide(const char* locale)
{ const char* s=dt_inherited_string(locale,get_era_bce_wide); return s?s:sldf_dates_era_bce(locale); }
const char* sldf_dates_era_ce_wide(const char* locale)
{ const char* s=dt_inherited_string(locale,get_era_ce_wide); return s?s:sldf_dates_era_ce(locale); }
const char* sldf_dates_era_bce_narrow(const char* locale)
{ const char* s=dt_inherited_string(locale,get_era_bce_narrow); return s?s:sldf_dates_era_bce(locale); }
const char* sldf_dates_era_ce_narrow(const char* locale)
{ const char* s=dt_inherited_string(locale,get_era_ce_narrow); return s?s:sldf_dates_era_ce(locale); }

const char* sldf_dates_day_period(const char* locale,const char* period)
{
    if(!period)return NULL;
    if(dt_streq(period,"midnight"))return dt_inherited_string(locale,get_day_midnight);
    if(dt_streq(period,"noon"))return dt_inherited_string(locale,get_day_noon);
    if(dt_streq(period,"morning"))return dt_inherited_string(locale,get_day_morning);
    if(dt_streq(period,"afternoon"))return dt_inherited_string(locale,get_day_afternoon);
    if(dt_streq(period,"evening"))return dt_inherited_string(locale,get_day_evening);
    if(dt_streq(period,"night"))return dt_inherited_string(locale,get_day_night);
    return NULL;
}

const char* sldf_dates_date_pattern(const char* locale,sldf_date_style_t style)
{
    if (style==SUTS_SLDF_DATE_STYLE_FULL) return dt_inherited_string(locale,get_date_full);
    if (style==SUTS_SLDF_DATE_STYLE_LONG) return dt_inherited_string(locale,get_date_long);
    if (style==SUTS_SLDF_DATE_STYLE_MEDIUM) return dt_inherited_string(locale,get_date_medium);
    if (style==SUTS_SLDF_DATE_STYLE_SHORT) return dt_inherited_string(locale,get_date_short);
    return NULL;
}

const char* sldf_dates_time_pattern(const char* locale,sldf_time_style_t style)
{
    if (style==SUTS_SLDF_TIME_STYLE_FULL) return dt_inherited_string(locale,get_time_full);
    if (style==SUTS_SLDF_TIME_STYLE_LONG) return dt_inherited_string(locale,get_time_long);
    if (style==SUTS_SLDF_TIME_STYLE_MEDIUM) return dt_inherited_string(locale,get_time_medium);
    if (style==SUTS_SLDF_TIME_STYLE_SHORT) return dt_inherited_string(locale,get_time_short);
    return NULL;
}

const char* sldf_dates_datetime_pattern(const char* locale,sldf_date_style_t style)
{
    if (style==SUTS_SLDF_DATE_STYLE_FULL) return dt_inherited_string(locale,get_datetime_full);
    if (style==SUTS_SLDF_DATE_STYLE_LONG) return dt_inherited_string(locale,get_datetime_long);
    if (style==SUTS_SLDF_DATE_STYLE_MEDIUM) return dt_inherited_string(locale,get_datetime_medium);
    if (style==SUTS_SLDF_DATE_STYLE_SHORT) return dt_inherited_string(locale,get_datetime_short);
    return NULL;
}

/* ── proleptic Gregorian calendar ──────────────────────────────────── */

bool sldf_dates_is_leap_year(int32_t year)
{
    long long y=year;
    return (y%4==0 && y%100!=0) || y%400==0;
}

uint8_t sldf_dates_days_in_month(int32_t year,uint8_t month)
{
    static const uint8_t days[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    if (month<1 || month>12) return 0u;
    if (month==2 && sldf_dates_is_leap_year(year)) return 29u;
    return days[month-1u];
}

bool sldf_dates_valid(const sldf_datetime_t* v)
{
    if (!v) return false;
    if (v->month<1 || v->month>12 || v->day<1) return false;
    if (v->day > sldf_dates_days_in_month(v->year,v->month)) return false;
    if (v->hour>23u || v->minute>59u || v->second>59u ||
        v->nanosecond>999999999u) return false;
    if (v->timezone_offset_minutes < -1439 || v->timezone_offset_minutes > 1439)
        return false;
    return true;
}

static long long dt_floor_div(long long a,long long b)
{
    long long q=a/b,r=a%b;
    if (r!=0 && ((r<0)!=(b<0))) q--;
    return q;
}

static long long dt_days_from_civil(int32_t year,unsigned m,unsigned d)
{
    long long y=(long long)year-(m<=2u); long long era;
    unsigned yoe,doy,doe,mp;
    era=dt_floor_div(y,400); yoe=(unsigned)(y-era*400);
    mp=(m>2u)?m-3u:m+9u;
    doy=(153u*mp+2u)/5u + d -1u;
    doe=yoe*365u+yoe/4u-yoe/100u+doy;
    return era*146097 + (long long)doe -719468;
}

static void dt_civil_from_days(long long z,int32_t* year,unsigned* month,unsigned* day)
{
    long long era; unsigned doe,yoe,doy,mp; int32_t y;
    z += 719468; era=dt_floor_div(z,146097); doe=(unsigned)(z-era*146097);
    yoe=(doe-doe/1460u+doe/36524u-doe/146096u)/365u;
    y=(int32_t)(yoe + (unsigned long long)era*400ull); /* era can be negative; adjusted below */
    /* Use signed arithmetic to preserve pre-common-era dates. */
    y=(int32_t)((long long)yoe + era*400);
    doy=doe-(365u*yoe+yoe/4u-yoe/100u); mp=(5u*doy+2u)/153u;
    *day=doy-(153u*mp+2u)/5u+1u; *month=mp<10u?mp+3u:mp-9u; y+=*month<=2u; *year=y;
}

int sldf_dates_weekday(int32_t year,uint8_t month,uint8_t day)
{
    long long d=dt_days_from_civil(year,month,day);
    long long r=(d+4)%7; if(r<0)r+=7; return (int)r;
}

uint16_t sldf_dates_days_in_year(int32_t year)
{
    return sldf_dates_is_leap_year(year) ? 366u : 365u;
}

int sldf_dates_day_of_year(int32_t year,uint8_t month,uint8_t day)
{
    uint8_t dim=sldf_dates_days_in_month(year,month);
    if (dim==0u || day<1u || day>dim) return -1;
    return (int)(dt_days_from_civil(year,month,day) -
                 dt_days_from_civil(year,1u,1u) + 1);
}

static size_t dt_day_of_year(const sldf_datetime_t* v)
{
    return (size_t)(dt_days_from_civil(v->year,v->month,v->day) -
                    dt_days_from_civil(v->year,1u,1u) +1);
}

static int dt_iso_week(const sldf_datetime_t* v,int32_t* week_year,int* week)
{
    long long d=dt_days_from_civil(v->year,v->month,v->day);
    int wd=sldf_dates_weekday(v->year,v->month,v->day); int iso_wd=(wd+6)%7;
    long long thursday=d-iso_wd+3; unsigned m,dummy_d; int32_t wy;
    long long jan4=dt_days_from_civil(0,1,4); /* initialized for static C99 */
    int jan4wd; long long monday;
    dt_civil_from_days(thursday,&wy,&m,&dummy_d);
    jan4=dt_days_from_civil(wy,1u,4u); jan4wd=sldf_dates_weekday(wy,1u,4u);
    monday=jan4-((jan4wd+6)%7);
    *week_year=wy; *week=(int)((thursday-monday)/7)+1; return 1;
}

bool sldf_dates_iso_week(int32_t year,uint8_t month,uint8_t day,
                         int32_t* week_year,int* week)
{
    sldf_datetime_t v;
    uint8_t dim;
    if (!week_year || !week) return false;
    dim=sldf_dates_days_in_month(year,month);
    if (dim==0u || day<1u || day>dim) return false;
    v.year=year; v.month=month; v.day=day;
    v.hour=0u; v.minute=0u; v.second=0u; v.nanosecond=0u;
    v.timezone_offset_minutes=0;
    return dt_iso_week(&v,week_year,week)!=0;
}

int sldf_dates_weekday_of_month(int32_t year,uint8_t month,uint8_t day)
{
    uint8_t dim=sldf_dates_days_in_month(year,month);
    if (dim==0u || day<1u || day>dim) return -1;
    return (int)(((int)day-1)/7)+1;
}

uint8_t sldf_dates_iso_weeks_in_year(int32_t year)
{
    int jan1=sldf_dates_weekday(year,1u,1u); /* 0=Sunday */
    if (jan1==4) return 53u;                 /* Thursday */
    if (jan1==3 && sldf_dates_is_leap_year(year)) return 53u; /* Wednesday leap */
    return 52u;
}

bool sldf_dates_add_days(const sldf_datetime_t* value, int64_t delta_days,
                         sldf_datetime_t* out)
{
    long long base, target, min_day, max_day;
    unsigned month, day;
    int32_t year;
    sldf_datetime_t result;
    if (!value || !out) return false;
    if (!sldf_dates_valid(value)) return false;
    base = dt_days_from_civil(value->year, value->month, value->day);
    min_day = dt_days_from_civil(INT32_MIN, 1u, 1u);
    max_day = dt_days_from_civil(INT32_MAX, 12u, 31u);
    if (delta_days > 0 && delta_days > max_day - base) return false;
    if (delta_days < 0 && delta_days < min_day - base) return false;
    target = base + (long long)delta_days;
    result = *value;
    dt_civil_from_days(target, &year, &month, &day);
    result.year = year;
    result.month = (uint8_t)month;
    result.day = (uint8_t)day;
    *out = result;
    return true;
}

bool sldf_dates_days_between(const sldf_datetime_t* a,
                             const sldf_datetime_t* b, int64_t* out_days)
{
    long long da, db;
    if (!a || !b || !out_days) return false;
    if (!sldf_dates_valid(a) || !sldf_dates_valid(b)) return false;
    da = dt_days_from_civil(a->year, a->month, a->day);
    db = dt_days_from_civil(b->year, b->month, b->day);
    *out_days = (int64_t)(db - da);
    return true;
}

int sldf_dates_iso_weekday(int32_t year,uint8_t month,uint8_t day)
{
    uint8_t dim=sldf_dates_days_in_month(year,month);
    int wd;
    if (dim==0u || day<1u || day>dim) return -1;
    wd=sldf_dates_weekday(year,month,day); /* 0=Sunday */
    return wd==0 ? 7 : wd;
}

static long long dt_jdn_from_gregorian(int32_t year,unsigned month,unsigned day)
{
    long long a=(14-(long long)month)/12;
    long long y=(long long)year+4800-a;
    long long m=(long long)month+12*a-3;
    return (long long)day + dt_floor_div(153*m+2,5) + 365*y + dt_floor_div(y,4) -
           dt_floor_div(y,100) + dt_floor_div(y,400) - 32045;
}
static long long dt_jdn_from_julian(int32_t year,unsigned month,unsigned day)
{
    long long a=(14-(long long)month)/12;
    long long y=(long long)year+4800-a;
    long long m=(long long)month+12*a-3;
    return (long long)day + dt_floor_div(153*m+2,5) + 365*y + dt_floor_div(y,4) - 32083;
}
static void dt_gregorian_from_jdn(long long jdn,int32_t* year,unsigned* month,unsigned* day,long long* year_ll)
{
    long long a=jdn+32044;
    long long b=dt_floor_div(4*a+3,146097);
    long long c=a-dt_floor_div(146097*b,4);
    long long d2=dt_floor_div(4*c+3,1461);
    long long e=c-dt_floor_div(1461*d2,4);
    long long m2=dt_floor_div(5*e+2,153);
    *day=(unsigned)(e-dt_floor_div(153*m2+2,5)+1);
    *month=(unsigned)(m2+3-12*dt_floor_div(m2,10));
    *year_ll=100*b+d2-4800+dt_floor_div(m2,10);
    *year=(int32_t)*year_ll;
}
static void dt_julian_from_jdn(long long jdn,int32_t* year,unsigned* month,unsigned* day,long long* year_ll)
{
    long long c=jdn+32082;
    long long d2=dt_floor_div(4*c+3,1461);
    long long e=c-dt_floor_div(1461*d2,4);
    long long m2=dt_floor_div(5*e+2,153);
    *day=(unsigned)(e-dt_floor_div(153*m2+2,5)+1);
    *month=(unsigned)(m2+3-12*dt_floor_div(m2,10));
    *year_ll=d2-4800+dt_floor_div(m2,10);
    *year=(int32_t)*year_ll;
}
static int dt_julian_valid(int32_t year,uint8_t month,uint8_t day)
{
    static const uint8_t days[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    uint8_t dim;
    if(month<1||month>12) return 0;
    dim=days[month-1u];
    if(month==2&&(year%4)==0) dim=29u;
    return day>=1u&&day<=dim;
}

bool sldf_dates_gregorian_to_julian(int32_t year, uint8_t month, uint8_t day,
                                    int32_t* out_year, uint8_t* out_month,
                                    uint8_t* out_day)
{
    long long jdn, yll;
    int32_t y; unsigned m, d;
    uint8_t dim;
    if(!out_year||!out_month||!out_day) return false;
    dim=sldf_dates_days_in_month(year,month);
    if(dim==0u||day<1u||day>dim) return false;
    jdn=dt_jdn_from_gregorian(year,month,day);
    dt_julian_from_jdn(jdn,&y,&m,&d,&yll);
    if(yll<INT32_MIN||yll>INT32_MAX) return false;
    *out_year=y; *out_month=(uint8_t)m; *out_day=(uint8_t)d;
    return true;
}

bool sldf_dates_julian_to_gregorian(int32_t year, uint8_t month, uint8_t day,
                                    int32_t* out_year, uint8_t* out_month,
                                    uint8_t* out_day)
{
    long long jdn, yll;
    int32_t y; unsigned m, d;
    if(!out_year||!out_month||!out_day) return false;
    if(!dt_julian_valid(year,month,day)) return false;
    jdn=dt_jdn_from_julian(year,month,day);
    dt_gregorian_from_jdn(jdn,&y,&m,&d,&yll);
    if(yll<INT32_MIN||yll>INT32_MAX) return false;
    *out_year=y; *out_month=(uint8_t)m; *out_day=(uint8_t)d;
    return true;
}

bool sldf_dates_to_iso_week_date(int32_t year, uint8_t month, uint8_t day,
                                 int32_t* iso_year, uint8_t* iso_week,
                                 uint8_t* iso_weekday)
{
    sldf_datetime_t v;
    int32_t wy;
    int wk, wd;
    uint8_t dim;
    if (!iso_year || !iso_week || !iso_weekday) return false;
    dim=sldf_dates_days_in_month(year,month);
    if (dim==0u || day<1u || day>dim) return false;
    v.year=year; v.month=month; v.day=day;
    v.hour=0u; v.minute=0u; v.second=0u; v.nanosecond=0u;
    v.timezone_offset_minutes=0;
    if (!dt_iso_week(&v,&wy,&wk)) return false;
    wd=sldf_dates_iso_weekday(year,month,day);
    if (wd<0) return false;
    *iso_year=wy;
    *iso_week=(uint8_t)wk;
    *iso_weekday=(uint8_t)wd;
    return true;
}

bool sldf_dates_from_iso_week_date(int32_t iso_year, uint8_t iso_week,
                                   uint8_t iso_weekday,
                                   int32_t* out_year, uint8_t* out_month,
                                   uint8_t* out_day)
{
    long long jan4, monday1, target, min_day, max_day;
    unsigned month, day;
    int32_t year;
    int jan4_wd;
    if (!out_year || !out_month || !out_day) return false;
    if (iso_week < 1u || iso_week > sldf_dates_iso_weeks_in_year(iso_year))
        return false;
    if (iso_weekday < 1u || iso_weekday > 7u) return false;
    jan4_wd=sldf_dates_iso_weekday(iso_year,1u,4u);
    if (jan4_wd<1) return false;
    jan4=dt_days_from_civil(iso_year,1u,4u);
    monday1=jan4-(jan4_wd-1);
    target=monday1+(long long)(iso_week-1u)*7+(iso_weekday-1u);
    min_day=dt_days_from_civil(INT32_MIN,1u,1u);
    max_day=dt_days_from_civil(INT32_MAX,12u,31u);
    if (target<min_day || target>max_day) return false;
    dt_civil_from_days(target,&year,&month,&day);
    *out_year=year;
    *out_month=(uint8_t)month;
    *out_day=(uint8_t)day;
    return true;
}

bool sldf_dates_add_months(const sldf_datetime_t* value, int64_t delta_months,
                           sldf_datetime_t* out)
{
    int64_t total;
    long long new_year_ll;
    unsigned new_month;
    uint8_t dim;
    sldf_datetime_t result;
    if (!value || !out) return false;
    if (!sldf_dates_valid(value)) return false;
    /* |year| <= 2^31, so year*12 fits int64 with huge headroom; guard delta. */
    if (delta_months > 4000000000LL || delta_months < -4000000000LL) return false;
    total = (int64_t)value->year * 12 + (int64_t)(value->month - 1u) + delta_months;
    new_year_ll = (long long)(total >= 0 ? total / 12 : -((-total + 11) / 12));
    if (new_year_ll < INT32_MIN || new_year_ll > INT32_MAX) return false;
    new_month = (unsigned)(total - (int64_t)new_year_ll * 12) + 1u;
    dim = sldf_dates_days_in_month((int32_t)new_year_ll, (uint8_t)new_month);
    result = *value;
    result.year = (int32_t)new_year_ll;
    result.month = (uint8_t)new_month;
    result.day = value->day > dim ? dim : value->day;
    *out = result;
    return true;
}

bool sldf_dates_add_years(const sldf_datetime_t* value, int64_t delta_years,
                          sldf_datetime_t* out)
{
    if (delta_years > 200000000LL || delta_years < -200000000LL) return false;
    return sldf_dates_add_months(value, delta_years * 12, out);
}

/* ── pattern scanner and field rendering ───────────────────────────── */

static int dt_alpha(char c){return (c>='A'&&c<='Z')||(c>='a'&&c<='z');}

static int dt_pattern_letter_supported(char c)
{
    static const char supported[]="GyuYMLdDEacQqwaWFBbhHkKmsSAzZXxOvVg";
    size_t i; for(i=0u;supported[i];i++) if(supported[i]==c) return 1; return 0;
}

static int dt_pattern_valid(const char* p)
{
    if(!p) return 0;
    while(*p){
        if(*p=='\''){p++;if(*p=='\''){p++;continue;}
            for(;;){if(!*p)return 0;if(*p=='\''){if(p[1]=='\''){p+=2;continue;}p++;break;}p++;}
            continue;}
        if(dt_alpha(*p)&&!dt_pattern_letter_supported(*p)) return 0;
        p++;
    } return 1;
}

static const char* dt_period_name(const char* locale,const char* s,const char* fallback)
{
    (void)locale; return s ? s : fallback;
}

static void dt_render_field(sucs_ex_char_t* out,size_t cap,size_t* pos,
                            const char* locale,char letter,size_t run,
                            const sldf_datetime_t* v,int* ok)
{
    const char* name=NULL;
    size_t month_index=(size_t)(v->month-1u);
    int wd=sldf_dates_weekday(v->year,v->month,v->day);

    switch(letter){
    case 'G': {
        int positive=v->year>0; size_t width=run;
        if(width<=3u) name=positive?sldf_dates_era_ce(locale):sldf_dates_era_bce(locale);
        else if(width==4u) name=positive?sldf_dates_era_ce_wide(locale):sldf_dates_era_bce_wide(locale);
        else name=positive?sldf_dates_era_ce_narrow(locale):sldf_dates_era_bce_narrow(locale);
        *ok &= dt_emit_utf8(out,cap,pos,name?name:(positive?"AD":"BC")); break; }
    case 'y': case 'Y': case 'u': {
        int32_t shown=v->year,wy; int week; long long value;
        if(letter=='y') shown=v->year>0?v->year:1-v->year;
        if(letter=='Y'){dt_iso_week(v,&wy,&week);shown=wy;}
        value=shown;
        if(letter=='y'&&run==2){int two=shown>=0?shown%100:(-shown)%100;*ok&=dt_emit_int(out,cap,pos,two,2u);}
        else *ok&=dt_emit_int(out,cap,pos,value,run);
        break; }
    case 'M': case 'L':
        if(run<=2u) *ok&=dt_emit_int(out,cap,pos,(long long)v->month,run==2u?2u:1u);
        else {
            name=(letter=='L'?sldf_dates_month_name_standalone:sldf_dates_month_name)(
                locale,month_index,
                run==3u?SUTS_SLDF_DATE_NAME_ABBREVIATED:
                run==4u?SUTS_SLDF_DATE_NAME_WIDE:SUTS_SLDF_DATE_NAME_NARROW);
            *ok &= dt_emit_utf8(out,cap,pos,name?name:"");
        } break;
    case 'd': *ok&=dt_emit_int(out,cap,pos,(long long)v->day,run==2u?2u:1u);break;
    case 'D': *ok&=dt_emit_int(out,cap,pos,(long long)dt_day_of_year(v),run>=3u?run:1u);break;
    case 'E':
        if(run<=3u) name=sldf_dates_weekday_name(locale,(size_t)wd,SUTS_SLDF_DATE_NAME_ABBREVIATED);
        else if(run==4u) name=sldf_dates_weekday_name(locale,(size_t)wd,SUTS_SLDF_DATE_NAME_WIDE);
        else name=sldf_dates_weekday_name(locale,(size_t)wd,SUTS_SLDF_DATE_NAME_NARROW);
        *ok&=dt_emit_utf8(out,cap,pos,name?name:"");break;
    case 'e': case 'c':
        if(run<=2u) *ok&=dt_emit_int(out,cap,pos,(long long)(wd+1),run==2u?2u:1u);
        else if(run==3u) name=(letter=='c'?sldf_dates_weekday_name_standalone:sldf_dates_weekday_name)(locale,(size_t)wd,SUTS_SLDF_DATE_NAME_ABBREVIATED);
        else if(run==4u) name=(letter=='c'?sldf_dates_weekday_name_standalone:sldf_dates_weekday_name)(locale,(size_t)wd,SUTS_SLDF_DATE_NAME_WIDE);
        else name=(letter=='c'?sldf_dates_weekday_name_standalone:sldf_dates_weekday_name)(locale,(size_t)wd,SUTS_SLDF_DATE_NAME_NARROW);
        if(run>2u) *ok&=dt_emit_utf8(out,cap,pos,name?name:"");
        break;
    case 'Q': case 'q': {
        int quarter=((int)v->month-1)/3+1; size_t quarter_index=(size_t)(quarter-1);
        if(run<=2u) *ok&=dt_emit_int(out,cap,pos,(long long)quarter,run==2u?2u:1u);
        else {
            sldf_date_name_width_t width=run==3u?SUTS_SLDF_DATE_NAME_ABBREVIATED:
                run==4u?SUTS_SLDF_DATE_NAME_WIDE:SUTS_SLDF_DATE_NAME_NARROW;
            name=(letter=='q'?sldf_dates_quarter_name_standalone:sldf_dates_quarter_name)(locale,quarter_index,width);
            *ok &= dt_emit_utf8(out,cap,pos,name?name:"");
        } break; }
    case 'a': name=v->hour<12u?sldf_dates_am(locale):sldf_dates_pm(locale); *ok&=dt_emit_utf8(out,cap,pos,name?name:(v->hour<12u?"AM":"PM"));break;
    case 'b':
        if(v->hour==0u) name=sldf_dates_day_period(locale,"midnight"); else if(v->hour==12u) name=sldf_dates_day_period(locale,"noon"); else name=v->hour<12u?sldf_dates_am(locale):sldf_dates_pm(locale);
        *ok&=dt_emit_utf8(out,cap,pos,dt_period_name(locale,name,v->hour==0u?"midnight":v->hour==12u?"noon":v->hour<12u?"AM":"PM"));break;
    case 'B':
        if(v->hour==0u) name=sldf_dates_day_period(locale,"midnight"); else if(v->hour==12u) name=sldf_dates_day_period(locale,"noon");
        else if(v->hour>=6u&&v->hour<12u) name=sldf_dates_day_period(locale,"morning");
        else if(v->hour>=12u&&v->hour<18u) name=sldf_dates_day_period(locale,"afternoon");
        else if(v->hour>=18u&&v->hour<21u) name=sldf_dates_day_period(locale,"evening"); else name=sldf_dates_day_period(locale,"night");
        *ok&=dt_emit_utf8(out,cap,pos,name?name:
            (v->hour==0u?"midnight":v->hour==12u?"noon":v->hour>=6u&&v->hour<12u?"morning":
             v->hour>=12u&&v->hour<18u?"afternoon":v->hour>=18u&&v->hour<21u?"evening":"night"));break;
    case 'h': {int h=(int)(v->hour%12u);if(!h)h=12;*ok&=dt_emit_int(out,cap,pos,h,run==2u?2u:1u);break;}
    case 'H': *ok&=dt_emit_int(out,cap,pos,(long long)v->hour,run==2u?2u:1u);break;
    case 'k': *ok&=dt_emit_int(out,cap,pos,(long long)(v->hour==0u?24u:v->hour),run==2u?2u:1u);break;
    case 'K': *ok&=dt_emit_int(out,cap,pos,(long long)(v->hour%12u),run==2u?2u:1u);break;
    case 'm': *ok&=dt_emit_int(out,cap,pos,(long long)v->minute,run==2u?2u:1u);break;
    case 's': *ok&=dt_emit_int(out,cap,pos,(long long)v->second,run==2u?2u:1u);break;
    case 'S': { /* first `run` fractional digits, padded */
        char frac[9]; size_t k; unsigned long x=v->nanosecond; char tmp[9]; size_t j;
        for(j=0;j<9;j++){tmp[8-j]=(char)('0'+(int)(x%10ul));x/=10ul;}
        for(j=0;j<9;j++)frac[j]=tmp[j];
        for(k=0u;k<run;k++) *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)(unsigned char)(k<9u?frac[k]:'0'));
        break; }
    case 'A': { unsigned long ms=((unsigned long)v->hour*3600ul+(unsigned long)v->minute*60ul+(unsigned long)v->second)*1000ul + (unsigned long)(v->nanosecond/1000000u); *ok&=dt_emit_int(out,cap,pos,(long long)ms,run); break; }
    case 'w': { int32_t wy;int week;dt_iso_week(v,&wy,&week);*ok&=dt_emit_int(out,cap,pos,(long long)week,run==2u?2u:1u);break; }
    case 'W': { /* weeks in month, Sunday-start approximation */ int first=sldf_dates_weekday(v->year,v->month,1u); int week=(int)(((int)v->day-1+first)/7)+1; *ok&=dt_emit_int(out,cap,pos,(long long)week,1u); break; }
    case 'F': *ok&=dt_emit_int(out,cap,pos,(long long)((v->day-1u)/7u +1u),1u);break;
    case 'g': *ok&=dt_emit_int(out,cap,pos,dt_days_from_civil(v->year,v->month,v->day)+2440588,run);break;
    default: break; }
}

/* Clean timezone renderer replaces verbose case body at dispatch time. */
static void dt_render_tz(sucs_ex_char_t* out,size_t cap,size_t* pos,
                         char letter,size_t run,int offset_minutes,int* ok)
{
    int neg=offset_minutes<0; int aoff=neg?-offset_minutes:offset_minutes; int hh=aoff/60,mm=aoff%60;
    char sign=neg?'-':'+'; int zero=offset_minutes==0;

    if(letter=='v'||letter=='V'){*ok&=dt_emit_ascii(out,cap,pos,"UTC");return;}
    if(letter=='X'&&zero){*ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)'Z');return;}
    if(letter=='Z'&&zero&&run!=4u){
        if(run==3u){*ok&=dt_emit_ascii(out,cap,pos,"+000000");return;}
        if(run==5u){*ok&=dt_emit_ascii(out,cap,pos,"+00:00:00");return;}
        *ok&=dt_emit_ascii(out,cap,pos,"+0000");return;
    }

    if(letter=='X'||letter=='x'){
        *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)(unsigned char)sign); *ok&=dt_emit_int(out,cap,pos,hh,2u);
        if(run==1u)return;
        if(run==3u||run==5u)*ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)':');
        *ok&=dt_emit_int(out,cap,pos,mm,2u); if(run==2u||run==3u)return;
        /* Offset seconds are not stored; render zero. */
        if(run==5u)*ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)':');
        *ok&=dt_emit_int(out,cap,pos,0,2u); return;
    }
    if(letter=='Z'){
        if(run==4u){ /* GMT+HH:MM */
            *ok&=dt_emit_ascii(out,cap,pos,"GMT"); *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)(unsigned char)sign); *ok&=dt_emit_int(out,cap,pos,hh,2u); *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)':'); *ok&=dt_emit_int(out,cap,pos,mm,2u); return;
        }
        if(run==5u){ /* +HH:MM:SS */
            *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)(unsigned char)sign); *ok&=dt_emit_int(out,cap,pos,hh,2u); *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)':'); *ok&=dt_emit_int(out,cap,pos,mm,2u); *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)':'); *ok&=dt_emit_int(out,cap,pos,0,2u); return;
        }
        if(run==3u){ /* +HHMMSS */
            *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)(unsigned char)sign); *ok&=dt_emit_int(out,cap,pos,hh,2u); *ok&=dt_emit_int(out,cap,pos,mm,2u); *ok&=dt_emit_int(out,cap,pos,0,2u); return;
        }
        /* +HHMM */ *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)(unsigned char)sign); *ok&=dt_emit_int(out,cap,pos,hh,2u); *ok&=dt_emit_int(out,cap,pos,mm,2u); return;
    }
    if(letter=='z'){ *ok&=dt_emit_ascii(out,cap,pos,"UTC"); if(!zero){ *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)(unsigned char)sign); *ok&=dt_emit_int(out,cap,pos,hh,2u); *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)':'); *ok&=dt_emit_int(out,cap,pos,mm,2u);} return; }
    /* O */
    *ok&=dt_emit_ascii(out,cap,pos,"GMT"); *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)(unsigned char)sign); *ok&=dt_emit_int(out,cap,pos,hh,2u); *ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)':'); *ok&=dt_emit_int(out,cap,pos,mm,2u);
}

/* Timezone fields are rendered by `dt_render_tz`. */
static int dt_format_pattern_impl(const char* locale,const char* pattern,
                                  const sldf_datetime_t* value,
                                  sucs_ex_char_t* out,size_t cap,size_t* pos)
{
    int ok=1; const char* p=pattern;
    while(*p){
        if(*p=='\''){p++;if(*p=='\''){ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)'\'');p++;continue;}
            while(*p){if(*p=='\''){if(p[1]=='\''){ok&=dt_emit(out,cap,pos,(sucs_ex_char_t)'\'');p+=2;continue;}p++;break;}
                {size_t n=dt_utf8_len(p);(void)dt_utf8_emit(out,cap,pos,p,n,&ok);p+=n;}}
            continue;}
        if(dt_alpha(*p)){
            char letter=*p; size_t run=1u; p++; while(*p==letter){run++;p++;}
            if(letter=='z'||letter=='Z'||letter=='X'||letter=='x'||letter=='O'||letter=='V'||letter=='v')
                dt_render_tz(out,cap,pos,letter,run,value->timezone_offset_minutes,&ok);
            else dt_render_field(out,cap,pos,locale,letter,run,value,&ok);
            continue;}
        {size_t n=dt_utf8_len(p);(void)dt_utf8_emit(out,cap,pos,p,n,&ok);p+=n;}
    } return ok;
}

suts_sldf_status_t sldf_dates_format_pattern(
    const char* locale,const char* pattern,const sldf_datetime_t* value,
    sucs_ex_char_t* out,size_t cap,size_t* out_len)
{
    size_t pos=0u;
    if(out_len)*out_len=0u;
    if(!locale||!pattern||!value||!out)return SUTS_SLDF_ERR_INVALID_ARG;
    if(!cap)return SUTS_SLDF_ERR_OVERFLOW;
    if(!sldf_locale_id_valid(locale))return SUTS_SLDF_ERR_BAD_TAG;
    if(!dt_pattern_valid(pattern))return SUTS_SLDF_ERR_INVALID_ARG;
    if(!sldf_dates_valid(value))return SUTS_SLDF_ERR_INVALID_ARG;
    if(!dt_core_anchor(locale))return SUTS_SLDF_NOT_FOUND;
    if(!dt_format_pattern_impl(locale,pattern,value,out,cap,&pos))
        return SUTS_SLDF_ERR_OVERFLOW;
    if(pos>=cap)return SUTS_SLDF_ERR_OVERFLOW;
    out[pos]=0u; if(out_len)*out_len=pos; return SUTS_SLDF_OK;
}

suts_sldf_status_t sldf_dates_format_date(
    const char* locale,sldf_date_style_t style,const sldf_datetime_t* value,
    sucs_ex_char_t* out,size_t cap,size_t* out_len)
{
    const char* pattern;
    if((unsigned)style>=SUTS_SLDF_DATE_STYLE_COUNT)return SUTS_SLDF_ERR_INVALID_ARG;
    if(!locale||!value||!out)return SUTS_SLDF_ERR_INVALID_ARG;
    if(!cap)return SUTS_SLDF_ERR_OVERFLOW;
    pattern=sldf_dates_date_pattern(locale,style); if(!pattern)return SUTS_SLDF_NOT_FOUND;
    return sldf_dates_format_pattern(locale,pattern,value,out,cap,out_len);
}

suts_sldf_status_t sldf_dates_format_time(
    const char* locale,sldf_time_style_t style,const sldf_datetime_t* value,
    sucs_ex_char_t* out,size_t cap,size_t* out_len)
{
    const char* pattern;
    if((unsigned)style>=SUTS_SLDF_TIME_STYLE_COUNT)return SUTS_SLDF_ERR_INVALID_ARG;
    if(!locale||!value||!out)return SUTS_SLDF_ERR_INVALID_ARG;
    if(!cap)return SUTS_SLDF_ERR_OVERFLOW;
    pattern=sldf_dates_time_pattern(locale,style); if(!pattern)return SUTS_SLDF_NOT_FOUND;
    return sldf_dates_format_pattern(locale,pattern,value,out,cap,out_len);
}

suts_sldf_status_t sldf_dates_format_datetime(
    const char* locale,sldf_date_style_t date_style,sldf_time_style_t time_style,
    const sldf_datetime_t* value,sucs_ex_char_t* out,size_t cap,size_t* out_len)
{
    size_t used=0u,n=0u; suts_sldf_status_t st; const char* p; const char* pattern;
    if(out_len)*out_len=0u;
    if(!locale||!value||!out)return SUTS_SLDF_ERR_INVALID_ARG;
    if(!cap)return SUTS_SLDF_ERR_OVERFLOW;
    if((unsigned)date_style>=SUTS_SLDF_DATE_STYLE_COUNT ||
       (unsigned)time_style>=SUTS_SLDF_TIME_STYLE_COUNT)return SUTS_SLDF_ERR_INVALID_ARG;
    if(!sldf_dates_valid(value))return SUTS_SLDF_ERR_INVALID_ARG;

    pattern=sldf_dates_datetime_pattern(locale,date_style);
    if(!pattern)return SUTS_SLDF_NOT_FOUND;
    p=pattern;
    while(*p){
        if(p[0]=='{'&&p[1]=='0'&&p[2]=='}'){
            st=sldf_dates_format_time(locale,time_style,value,out+used,cap-used,&n);
            if(st!=SUTS_SLDF_OK)return st;
            used+=n;p+=3;continue;
        }
        if(p[0]=='{'&&p[1]=='1'&&p[2]=='}'){
            st=sldf_dates_format_date(locale,date_style,value,out+used,cap-used,&n);
            if(st!=SUTS_SLDF_OK)return st;
            used+=n;p+=3;continue;
        }
        if(*p=='\''){ /* CLDR quoted literal */
            p++;
            if(*p=='\''){if(!dt_emit(out,cap,&used,(sucs_ex_char_t)'\''))return SUTS_SLDF_ERR_OVERFLOW;p++;continue;}
            while(*p){
                if(*p=='\''){if(p[1]=='\''){if(!dt_emit(out,cap,&used,(sucs_ex_char_t)'\''))return SUTS_SLDF_ERR_OVERFLOW;p+=2;continue;}p++;break;}
                {size_t k=dt_utf8_len(p);if(!dt_emit_utf8_slice(out,cap,&used,p,k))return SUTS_SLDF_ERR_OVERFLOW;p+=k;}
            }
            continue;
        }
        {size_t k=dt_utf8_len(p);if(!dt_emit_utf8_slice(out,cap,&used,p,k))return SUTS_SLDF_ERR_OVERFLOW;p+=k;}
    }
    if(used>=cap)return SUTS_SLDF_ERR_OVERFLOW;
    out[used]=0u;if(out_len)*out_len=used;return SUTS_SLDF_OK;
}

suts_sldf_status_t sldf_dates_format_interval(
    const char* locale,const sldf_datetime_t* start,const sldf_datetime_t* end,
    sldf_date_style_t date_style,sldf_time_style_t time_style,
    sucs_ex_char_t* out,size_t cap,size_t* out_len)
{
    size_t used=0u,n=0u; suts_sldf_status_t st;
    if(out_len)*out_len=0u;
    if(!locale||!start||!end||!out)return SUTS_SLDF_ERR_INVALID_ARG;
    if(!cap)return SUTS_SLDF_ERR_OVERFLOW;
    if(!sldf_dates_valid(start)||!sldf_dates_valid(end))return SUTS_SLDF_ERR_INVALID_ARG;

    if(start->year==end->year&&start->month==end->month&&start->day==end->day){
        /* Compact same-day interval: date once, then start - end time. */
        st=sldf_dates_format_date(locale,date_style,start,out,cap,&used);
        if(st!=SUTS_SLDF_OK)return st;
        if(!dt_emit(out,cap,&used,(sucs_ex_char_t)' '))return SUTS_SLDF_ERR_OVERFLOW;
        st=sldf_dates_format_time(locale,time_style,start,out+used,cap-used,&n);
        if(st!=SUTS_SLDF_OK)return st;
        used+=n;
        if(!dt_emit_ascii(out,cap,&used," - "))return SUTS_SLDF_ERR_OVERFLOW;
        st=sldf_dates_format_time(locale,time_style,end,out+used,cap-used,&n);
        if(st!=SUTS_SLDF_OK)return st;
        used+=n;
        if(out_len)*out_len=used;
        return SUTS_SLDF_OK;
    }

    /* Cross-day interval: full start - full end. */
    st=sldf_dates_format_datetime(locale,date_style,time_style,start,out,cap,&used);
    if(st!=SUTS_SLDF_OK)return st;
    if(!dt_emit_ascii(out,cap,&used," - "))return SUTS_SLDF_ERR_OVERFLOW;
    st=sldf_dates_format_datetime(locale,date_style,time_style,end,out+used,cap-used,&n);
    if(st!=SUTS_SLDF_OK)return st;
    used+=n; if(out_len)*out_len=used; return SUTS_SLDF_OK;
}

/* ── validation ────────────────────────────────────────────────────── */

suts_sldf_status_t sldf_dates_registry_validate(sldf_date_validation_t* out)
{
    const sldf_dates_generated_t* g=&suts_sldf_dates_generated; size_t i=0u,slots=0u;
    if(out){out->code=SUTS_SLDF_DATE_VALID_OK;out->record=(size_t)-1;out->message="ok";}
    if(!g->records||!g->record_count)goto bad_record;
    if(!g->index||!g->index_size||(g->index_size&(g->index_size-1u))!=0u)goto bad_index;
    for(i=0u;i<g->record_count;i++){
        const sldf_date_record_t* r=&g->records[i]; size_t k;
        if(!r->tag||!dt_probe(r->tag))goto bad_tag;
        if(i>0u&&dt_strcmp(g->records[i-1u].tag,r->tag)>=0)goto bad_tag;
        if(r->months)for(k=0u;k<12u;k++){if(!r->months[k].wide)goto bad_name;if(!r->months[k].wide[0])goto bad_name;}
        if(r->months_standalone)for(k=0u;k<12u;k++){if(!r->months_standalone[k].wide)goto bad_name;if(!r->months_standalone[k].wide[0])goto bad_name;}
        if(r->weekdays)for(k=0u;k<7u;k++){if(!r->weekdays[k].wide)goto bad_name;if(!r->weekdays[k].wide[0])goto bad_name;}
        if(r->weekdays_standalone)for(k=0u;k<7u;k++){if(!r->weekdays_standalone[k].wide)goto bad_name;if(!r->weekdays_standalone[k].wide[0])goto bad_name;}
        if(r->quarters)for(k=0u;k<4u;k++){if(!r->quarters[k].wide)goto bad_name;if(!r->quarters[k].wide[0])goto bad_name;}
        if(r->quarters_standalone)for(k=0u;k<4u;k++){if(!r->quarters_standalone[k].wide)goto bad_name;if(!r->quarters_standalone[k].wide[0])goto bad_name;}
        if(!dt_pattern_valid(r->date_full)&&r->date_full)goto bad_pattern;
        if(!dt_pattern_valid(r->date_long)&&r->date_long)goto bad_pattern;
        if(!dt_pattern_valid(r->date_medium)&&r->date_medium)goto bad_pattern;
        if(!dt_pattern_valid(r->date_short)&&r->date_short)goto bad_pattern;
        if(!dt_pattern_valid(r->time_full)&&r->time_full)goto bad_pattern;
        if(!dt_pattern_valid(r->time_long)&&r->time_long)goto bad_pattern;
        if(!dt_pattern_valid(r->time_medium)&&r->time_medium)goto bad_pattern;
        if(!dt_pattern_valid(r->time_short)&&r->time_short)goto bad_pattern;
        if(!dt_pattern_valid(r->datetime_full)&&r->datetime_full)goto bad_pattern;
        if(!dt_pattern_valid(r->datetime_long)&&r->datetime_long)goto bad_pattern;
        if(!dt_pattern_valid(r->datetime_medium)&&r->datetime_medium)goto bad_pattern;
        if(!dt_pattern_valid(r->datetime_short)&&r->datetime_short)goto bad_pattern;
    }
    for(i=0u;i<g->index_size;i++){uint16_t v=g->index[i];if(v!=DT_INDEX_EMPTY){if((size_t)v>=g->record_count)goto bad_index;slots++;}}
    if(slots!=g->record_count)goto bad_index;
    return SUTS_SLDF_OK;
bad_record: if(out){out->code=SUTS_SLDF_DATE_VALID_BAD_RECORD;out->record=i;out->message="bad record";} return SUTS_SLDF_ERR_INVALID_DATA;
bad_tag: if(out){out->code=SUTS_SLDF_DATE_VALID_BAD_TAG;out->record=i;out->message="bad tag";} return SUTS_SLDF_ERR_INVALID_DATA;
bad_name: if(out){out->code=SUTS_SLDF_DATE_VALID_BAD_NAME;out->record=i;out->message="bad name";} return SUTS_SLDF_ERR_INVALID_DATA;
bad_pattern: if(out){out->code=SUTS_SLDF_DATE_VALID_BAD_PATTERN;out->record=i;out->message="bad pattern";} return SUTS_SLDF_ERR_INVALID_DATA;
bad_index: if(out){out->code=SUTS_SLDF_DATE_VALID_BAD_INDEX;out->record=i;out->message="bad index";} return SUTS_SLDF_ERR_INVALID_DATA;
}
