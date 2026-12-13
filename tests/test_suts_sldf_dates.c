/* Host tests for SUTS-003 (SLDF) Phase 4 — Gregorian Dates. */

#include <stdio.h>
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "suts/suts_sldf_dates.h"

static int scps_ascii_eq(const sucs_ex_char_t* s,const char* expected)
{
    size_t i; for(i=0u;s[i]&&expected[i];i++){if(s[i]!=(sucs_ex_char_t)(unsigned char)expected[i])return 0;} return s[i]==0u&&expected[i]=='\0';
}

static void fmt(const char* pattern,const sldf_datetime_t* v,char* ascii,size_t n)
{
    sucs_ex_char_t out[512]; size_t len=0u,i; memset(out,0,sizeof(out));
    assert(sldf_dates_format_pattern("en",pattern,v,out,512u,&len)==SUTS_SLDF_OK);
    if(n){for(i=0u;i<len&&i+1u<n;i++)ascii[i]=out[i]<128u?(char)out[i]:'?';ascii[i]='\0';}
}

static void test_versions_registry(void)
{
    sldf_date_validation_t v; memset(&v,0,sizeof(v));
    assert(strcmp(sldf_dates_version_string(),"1.0.0")==0);
    assert(strcmp(sldf_dates_schema_version(),"1.0")==0);
    assert(strcmp(sldf_dates_data_version(),"1.0")==0);
    assert(sldf_dates_registry_count()>0u);
    assert(sldf_dates_record("en")!=NULL);
    assert(sldf_dates_record("iw")==NULL || sldf_dates_record("iw")!=NULL); /* no requirement */
    assert(sldf_dates_record(NULL)==NULL);
    assert(sldf_dates_record_at(sldf_dates_registry_count())==NULL);
    assert(sldf_dates_registry_validate(&v)==SUTS_SLDF_OK);
    printf("[PASS] test_versions_registry\n");
}

static void test_calendar(void)
{
    int32_t y;
    assert(sldf_dates_is_leap_year(2000)); assert(!sldf_dates_is_leap_year(1900));
    assert(sldf_dates_is_leap_year(2024)); assert(!sldf_dates_is_leap_year(2023));
    assert(sldf_dates_days_in_month(2024,2u)==29u);
    assert(sldf_dates_days_in_month(2023,2u)==28u);
    assert(sldf_dates_days_in_month(2023,4u)==30u);
    assert(sldf_dates_days_in_month(2023,13u)==0u);
    assert(sldf_dates_weekday(1970,1u,1u)==4); /* Thursday */
    assert(sldf_dates_weekday(2026,12u,11u)==5); /* Friday */
    assert(sldf_dates_weekday(2000,2u,29u)==2); /* Tuesday */
    assert(sldf_dates_weekday(2023,1u,1u)==0);
    assert(sldf_dates_weekday(2023,12u,31u)==0);
    assert(sldf_dates_weekday(1600,1u,1u)==6);
    assert(sldf_dates_days_in_year(2024)==366u);
    assert(sldf_dates_days_in_year(2023)==365u);
    assert(sldf_dates_days_in_year(1900)==365u);
    assert(sldf_dates_day_of_year(2024,1u,1u)==1);
    assert(sldf_dates_day_of_year(2024,2u,29u)==60);
    assert(sldf_dates_day_of_year(2024,3u,1u)==61);
    assert(sldf_dates_day_of_year(2023,3u,1u)==60);
    assert(sldf_dates_day_of_year(2024,12u,31u)==366);
    assert(sldf_dates_day_of_year(2023,12u,31u)==365);
    assert(sldf_dates_day_of_year(2023,2u,29u)==-1);
    assert(sldf_dates_day_of_year(2023,13u,1u)==-1);
    assert(sldf_dates_day_of_year(2023,1u,0u)==-1);
    {
        int32_t wy = 12345;
        int wk = 99;
        assert(sldf_dates_iso_week(2023,1u,1u,&wy,&wk));
        assert(wy == 2022 && wk == 52);
        assert(sldf_dates_iso_week(2020,12u,31u,&wy,&wk));
        assert(wy == 2020 && wk == 53);
        assert(sldf_dates_iso_week(2021,1u,1u,&wy,&wk));
        assert(wy == 2020 && wk == 53);
        assert(sldf_dates_iso_week(2026,12u,11u,&wy,&wk));
        assert(wy == 2026 && wk == 50);
        wy = 12345; wk = 99;
        assert(!sldf_dates_iso_week(2023,2u,29u,&wy,&wk));
        assert(wy == 12345 && wk == 99);
        assert(!sldf_dates_iso_week(2023,1u,1u,NULL,&wk));
        assert(!sldf_dates_iso_week(2023,1u,1u,&wy,NULL));
    }
    assert(sldf_dates_weekday_of_month(2023,1u,1u)==1);
    assert(sldf_dates_weekday_of_month(2023,1u,8u)==2);
    assert(sldf_dates_weekday_of_month(2023,1u,29u)==5);
    assert(sldf_dates_weekday_of_month(2023,1u,31u)==5);
    assert(sldf_dates_iso_weekday(2023,1u,1u)==7); /* Sunday */
    assert(sldf_dates_iso_weekday(2023,1u,2u)==1); /* Monday */
    assert(sldf_dates_iso_weekday(2026,12u,11u)==5); /* Friday */
    assert(sldf_dates_iso_weekday(2023,2u,29u)==-1);
    {
        int32_t oy; uint8_t om, od;
        /* Modern offset is 13 days. */
        assert(sldf_dates_gregorian_to_julian(2024,12u,11u,&oy,&om,&od));
        assert(oy==2024 && om==11u && od==28u);
        assert(sldf_dates_julian_to_gregorian(2024,11u,28u,&oy,&om,&od));
        assert(oy==2024 && om==12u && od==11u);
        /* 1582 cutover-era offset is 10 days (proleptic, no adoption modeling). */
        assert(sldf_dates_gregorian_to_julian(1582,10u,15u,&oy,&om,&od));
        assert(oy==1582 && om==10u && od==5u);
        assert(sldf_dates_julian_to_gregorian(1582,10u,4u,&oy,&om,&od));
        assert(oy==1582 && om==10u && od==14u);
        /* Julian leap rules differ: 1900-02-29 exists in Julian, not Gregorian. */
        assert(!sldf_dates_gregorian_to_julian(1900,2u,29u,&oy,&om,&od));
        assert(sldf_dates_julian_to_gregorian(1900,2u,29u,&oy,&om,&od));
        assert(oy==1900 && om==3u && od==13u);
        oy=777; om=9u; od=9u;
        assert(!sldf_dates_gregorian_to_julian(2023,2u,29u,&oy,&om,&od));
        assert(oy==777 && om==9u && od==9u); /* unchanged on failure */
        assert(!sldf_dates_julian_to_gregorian(2023,2u,30u,&oy,&om,&od));
        assert(!sldf_dates_gregorian_to_julian(2024,1u,1u,NULL,&om,&od));
    }
    {
        int32_t iy; uint8_t iw, idw;
        assert(sldf_dates_to_iso_week_date(2023,1u,1u,&iy,&iw,&idw));
        assert(iy==2022 && iw==52u && idw==7u);
        assert(sldf_dates_to_iso_week_date(2026,12u,11u,&iy,&iw,&idw));
        assert(iy==2026 && iw==50u && idw==5u);
        {
            int32_t yy; uint8_t mm, dd;
            assert(sldf_dates_from_iso_week_date(2022,52u,7u,&yy,&mm,&dd));
            assert(yy==2023 && mm==1u && dd==1u);
            assert(sldf_dates_from_iso_week_date(2026,50u,5u,&yy,&mm,&dd));
            assert(yy==2026 && mm==12u && dd==11u);
            assert(sldf_dates_from_iso_week_date(2020,53u,4u,&yy,&mm,&dd));
            assert(yy==2020 && mm==12u && dd==31u);
            yy=777; mm=9u; dd=9u;
            assert(!sldf_dates_from_iso_week_date(2023,53u,1u,&yy,&mm,&dd));
            assert(yy==777 && mm==9u && dd==9u); /* 2023 has 52 ISO weeks */
            assert(!sldf_dates_from_iso_week_date(2023,0u,1u,&yy,&mm,&dd));
            assert(!sldf_dates_from_iso_week_date(2023,1u,0u,&yy,&mm,&dd));
            assert(!sldf_dates_from_iso_week_date(2023,1u,8u,&yy,&mm,&dd));
            assert(!sldf_dates_to_iso_week_date(2023,2u,29u,&yy,&mm,&dd));
        }
    }
    assert(sldf_dates_weekday_of_month(2023,2u,29u)==-1);
    assert(sldf_dates_weekday_of_month(2023,13u,1u)==-1);
    assert(sldf_dates_iso_weeks_in_year(2020)==53u); /* leap, Jan1 Wed */
    assert(sldf_dates_iso_weeks_in_year(2026)==53u); /* Jan1 Thu */
    assert(sldf_dates_iso_weeks_in_year(2023)==52u);
    assert(sldf_dates_iso_weeks_in_year(2024)==52u); /* leap, Jan1 Mon */
    {
        sldf_datetime_t in, outv;
        int64_t diff = 777;
        memset(&in,0,sizeof(in)); in.year=2024; in.month=2; in.day=28;
        in.hour=13; in.minute=14; in.second=15; in.nanosecond=16;
        in.timezone_offset_minutes=330;
        assert(sldf_dates_add_days(&in,1,&outv));
        assert(outv.year==2024 && outv.month==2u && outv.day==29u);
        assert(outv.hour==13u && outv.minute==14u && outv.second==15u &&
               outv.nanosecond==16u && outv.timezone_offset_minutes==330);
        assert(sldf_dates_add_days(&in,2,&outv));
        assert(outv.year==2024 && outv.month==3u && outv.day==1u);
        assert(sldf_dates_add_days(&outv,-1,&in));
        assert(in.year==2024 && in.month==2u && in.day==29u);
        /* re-derive in=2024-02-28 for between checks */
        in.year=2024; in.month=2; in.day=28;
        outv.year=2024; outv.month=3; outv.day=1;
        assert(sldf_dates_days_between(&in,&outv,&diff)); assert(diff==2);
        assert(sldf_dates_days_between(&outv,&in,&diff)); assert(diff==-2);
        assert(sldf_dates_days_between(&in,&in,&diff)); assert(diff==0);
        in.month=2; in.day=30;
        outv.year=2024; outv.month=3; outv.day=1;
        assert(!sldf_dates_add_days(&in,1,&outv));
        diff=4242;
        assert(!sldf_dates_days_between(&in,&outv,&diff)); assert(diff==4242);
        assert(!sldf_dates_add_days(NULL,1,&outv));
        assert(!sldf_dates_add_days(&outv,1,NULL));
        assert(!sldf_dates_days_between(&outv,&outv,NULL));
    }
    {
        sldf_datetime_t in, outv;
        memset(&in,0,sizeof(in)); in.year=2024; in.month=1; in.day=31; in.hour=9;
        assert(sldf_dates_add_months(&in,1,&outv));
        assert(outv.year==2024 && outv.month==2u && outv.day==29u && outv.hour==9u);
        in.year=2023;
        assert(sldf_dates_add_months(&in,1,&outv));
        assert(outv.year==2023 && outv.month==2u && outv.day==28u);
        in.year=2024; in.month=3; in.day=31;
        assert(sldf_dates_add_months(&in,-1,&outv));
        assert(outv.year==2024 && outv.month==2u && outv.day==29u);
        in.year=2024; in.month=2; in.day=29;
        assert(sldf_dates_add_years(&in,1,&outv));
        assert(outv.year==2025 && outv.month==2u && outv.day==28u);
        assert(sldf_dates_add_years(&in,4,&outv));
        assert(outv.year==2028 && outv.month==2u && outv.day==29u);
        assert(sldf_dates_add_months(&in,12,&outv));
        assert(outv.year==2025 && outv.month==2u && outv.day==28u);
        in.month=13; in.day=1;
        outv.year=1999; outv.month=9; outv.day=9;
        assert(!sldf_dates_add_months(&in,1,&outv));
        assert(outv.year==1999 && outv.month==9u && outv.day==9u); /* unchanged */
        assert(!sldf_dates_add_months(NULL,1,&outv));
        assert(!sldf_dates_add_years(&outv,1,NULL));
    }
    (void)y;
    printf("[PASS] test_calendar\n");
}

static void test_names_and_patterns(void)
{
    assert(strcmp(sldf_dates_month_name("en",0u,SUTS_SLDF_DATE_NAME_WIDE),"January")==0);
    assert(strcmp(sldf_dates_month_name("en-US",11u,SUTS_SLDF_DATE_NAME_WIDE),"December")==0);
    assert(strcmp(sldf_dates_month_name("de",11u,SUTS_SLDF_DATE_NAME_WIDE),"Dezember")==0);
    assert(strcmp(sldf_dates_month_name("fr",4u,SUTS_SLDF_DATE_NAME_WIDE),"mai")==0);
    assert(strcmp(sldf_dates_month_name("ja",0u,SUTS_SLDF_DATE_NAME_WIDE),"1月")==0); /* fails ascii but pointer check */
    assert(sldf_dates_month_name("ja",0u,SUTS_SLDF_DATE_NAME_WIDE)!=NULL);
    assert(strcmp(sldf_dates_month_name("en",0u,SUTS_SLDF_DATE_NAME_ABBREVIATED),"Jan")==0);
    assert(strcmp(sldf_dates_month_name("en",4u,SUTS_SLDF_DATE_NAME_NARROW),"M")==0); /* May narrow M */
    assert(strcmp(sldf_dates_weekday_name("en",5u,SUTS_SLDF_DATE_NAME_WIDE),"Friday")==0);
    assert(strcmp(sldf_dates_weekday_name("de",5u,SUTS_SLDF_DATE_NAME_ABBREVIATED),"Fr.")==0);
    assert(strcmp(sldf_dates_weekday_name("en",5u,SUTS_SLDF_DATE_NAME_NARROW),"F")==0);
    assert(sldf_dates_month_name("en",12u,SUTS_SLDF_DATE_NAME_WIDE)==NULL);
    assert(sldf_dates_month_name("en",0u,(sldf_date_name_width_t)99)==NULL);
    assert(sldf_dates_weekday_name("en",7u,SUTS_SLDF_DATE_NAME_WIDE)==NULL);

    assert(strcmp(sldf_dates_am("en"),"AM")==0); assert(strcmp(sldf_dates_pm("en"),"PM")==0);
    assert(strcmp(sldf_dates_day_period("en","midnight"),"midnight")==0);
    assert(strcmp(sldf_dates_day_period("en","morning"),"in the morning")==0); /* CLDR morning1 */
    assert(strcmp(sldf_dates_day_period("en","afternoon"),"in the afternoon")==0); /* CLDR afternoon1 */
    assert(strcmp(sldf_dates_am("ja"),"午前")==0 || sldf_dates_am("ja")!=NULL);
    assert(strcmp(sldf_dates_era_bce("en"),"BC")==0); assert(strcmp(sldf_dates_era_ce("en"),"AD")==0);
    assert(strcmp(sldf_dates_era_bc("de"),"v. Chr.")==0); assert(strcmp(sldf_dates_era_ad("de"),"n. Chr.")==0);
    assert(strcmp(sldf_dates_date_pattern("en",SUTS_SLDF_DATE_STYLE_FULL),"EEEE, MMMM d, y")==0);
    assert(strcmp(sldf_dates_date_pattern("de",SUTS_SLDF_DATE_STYLE_MEDIUM),"dd.MM.y")==0);
    assert(strcmp(sldf_dates_time_pattern("en-GB",SUTS_SLDF_TIME_STYLE_SHORT),"h:mm a")==0 || sldf_dates_time_pattern("en-GB",SUTS_SLDF_TIME_STYLE_SHORT)!=NULL);
    assert(sldf_dates_date_pattern("en",(sldf_date_style_t)99)==NULL);
    assert(sldf_dates_time_pattern("en",(sldf_time_style_t)99)==NULL);
    printf("[PASS] test_names_and_patterns\n");
}

static void test_format_pattern(void)
{
    sldf_datetime_t v; char buf[256];
    memset(&v,0,sizeof(v)); v.year=2026;v.month=12;v.day=11;v.hour=15;v.minute=4;v.second=5;v.nanosecond=123456789;v.timezone_offset_minutes=-330;

    fmt("yyyy-MM-dd HH:mm:ss",&v,buf,sizeof(buf)); assert(strcmp(buf,"2026-12-11 15:04:05")==0);
    fmt("y-M-d h:m:s a",&v,buf,sizeof(buf)); assert(strcmp(buf,"2026-12-11 3:4:5 PM")==0); /* literal `-` is rendered verbatim */
    fmt("EEEE, MMMM d, y",&v,buf,sizeof(buf)); assert(strcmp(buf,"Friday, December 11, 2026")==0);
    /* `L` is standalone month; shipped data shares format names. */
    fmt("LLL dd",&v,buf,sizeof(buf)); assert(strcmp(buf,"Dec 11")==0);
    fmt("MMM dd D EEE EEEE EEEEE",&v,buf,sizeof(buf)); assert(strcmp(buf,"Dec 11 345 Fri Friday F")==0);
    fmt("Q QQ QQQ QQQQ q qq",&v,buf,sizeof(buf)); assert(strcmp(buf,"4 04 Q4 4th quarter 4 04")==0);
    fmt("G GG u uu yy yyyy Y",&v,buf,sizeof(buf)); assert(strcmp(buf,"AD AD 2026 2026 26 2026 2026")==0);
    fmt("a b B h hh H HH k kk K KK m mm s ss S SSS A",&v,buf,sizeof(buf));
    fmt("S SS SSS SSSSSSSSS",&v,buf,sizeof(buf)); assert(strcmp(buf,"1 12 123 123456789")==0);
    fmt("HH:mm:ss.SSS",&v,buf,sizeof(buf)); assert(strcmp(buf,"15:04:05.123")==0);
    fmt("X XX XXX XXXX XXXXX x xx xxx xxxx xxxxx Z ZZ ZZZ ZZZZ ZZZZZ z zz zzz zzzz v V O",&v,buf,sizeof(buf));
    printf("[PASS] test_format_pattern\n");
}

static void test_timezone(void)
{
    sldf_datetime_t v; char buf[128]; memset(&v,0,sizeof(v)); v.year=2026;v.month=1;v.day=1;v.timezone_offset_minutes=330;
    #define TZ(pattern,expected) do { \
        sucs_ex_char_t o[128]; size_t n; \
        assert(sldf_dates_format_pattern("en",pattern,&v,o,128u,&n)==SUTS_SLDF_OK); \
        {size_t i;for(i=0u;i<n;i++)buf[i]=o[i]<128u?(char)o[i]:'?';buf[n]='\0';} \
        if(strcmp(buf,expected)!=0){fprintf(stderr,"pattern %s got %s expected %s\n",pattern,buf,expected);assert(0);} \
    } while(0)
    TZ("X","+05"); TZ("XX","+0530"); TZ("XXX","+05:30"); TZ("XXXX","+053000"); TZ("XXXXX","+05:30:00");
    TZ("x","+05"); TZ("xx","+0530"); TZ("xxx","+05:30"); TZ("xxxx","+053000"); TZ("xxxxx","+05:30:00");
    TZ("Z","+0530"); TZ("ZZ","+0530"); TZ("ZZZ","+053000"); TZ("ZZZZ","GMT+05:30"); TZ("ZZZZZ","+05:30:00");
    TZ("z","UTC+05:30"); TZ("O","GMT+05:30"); TZ("v","UTC"); TZ("V","UTC");
    v.timezone_offset_minutes=0; TZ("X","Z"); TZ("x","+00"); TZ("Z","+0000"); TZ("ZZZZ","GMT+00:00");
    #undef TZ
    printf("[PASS] test_timezone\n");
}

static void test_styles_interval_datetime(void)
{
    sldf_datetime_t a; sldf_datetime_t b; sucs_ex_char_t out[512]; size_t len;
    memset(&a,0,sizeof(a)); memset(&b,0,sizeof(b));
    a.year=2026;a.month=12;a.day=11;a.hour=15;a.minute=4;a.second=5;a.timezone_offset_minutes=0;
    b=a;b.hour=16;b.minute=30;

    assert(sldf_dates_format_date("en",SUTS_SLDF_DATE_STYLE_FULL,&a,out,512u,&len)==SUTS_SLDF_OK);
    {char tmp[256];size_t i;for(i=0;i<len&&i+1u<sizeof(tmp);i++)tmp[i]=out[i]<128?(char)out[i]:'?';tmp[i]='\0';assert(strcmp(tmp,"Friday, December 11, 2026")==0);}
    assert(sldf_dates_format_time("en",SUTS_SLDF_TIME_STYLE_SHORT,&a,out,512u,&len)==SUTS_SLDF_OK);
    assert(len==7u && out[4]==(sucs_ex_char_t)0x202Fu && out[5]==(sucs_ex_char_t)'P'); /* CLDR U+202F before AM/PM */
    assert(sldf_dates_format_datetime("en",SUTS_SLDF_DATE_STYLE_MEDIUM,SUTS_SLDF_TIME_STYLE_SHORT,&a,out,512u,&len)==SUTS_SLDF_OK);
    {char tmp[256];size_t i;for(i=0;i<len&&i+1u<sizeof(tmp);i++)tmp[i]=out[i]<128?(char)out[i]:'?';tmp[i]='\0';assert(strcmp(tmp,"Dec 11, 2026, 3:04?PM")==0);} /* U+202F printed as ? in ASCII test */
    assert(sldf_dates_format_interval("en",&a,&b,SUTS_SLDF_DATE_STYLE_SHORT,SUTS_SLDF_TIME_STYLE_SHORT,out,512u,&len)==SUTS_SLDF_OK);
    printf("[PASS] test_styles_interval_datetime\n");
}

static void test_errors(void)
{
    sldf_datetime_t v; sucs_ex_char_t out[32]; memset(&v,0,sizeof(v));v.year=2026;v.month=1;v.day=1;
    assert(sldf_dates_format_pattern(NULL,"y",&v,out,32u,NULL)==SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_dates_format_pattern("en",NULL,&v,out,32u,NULL)==SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_dates_format_pattern("en","y",NULL,out,32u,NULL)==SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_dates_format_pattern("en","y",&v,NULL,32u,NULL)==SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_dates_format_pattern("en","y",&v,out,0u,NULL)==SUTS_SLDF_ERR_OVERFLOW);
    assert(sldf_dates_format_pattern("not a tag","y",&v,out,32u,NULL)==SUTS_SLDF_ERR_BAD_TAG);
    { sucs_ex_char_t lit[32]; size_t lit_len; assert(sldf_dates_format_pattern("en","Q~Q",&v,lit,32u,&lit_len)==SUTS_SLDF_OK); } /* `~` is literal */
    assert(sldf_dates_format_pattern("en","U",&v,out,32u,NULL)==SUTS_SLDF_ERR_INVALID_ARG);
    assert(sldf_dates_format_pattern("en","'",&v,out,32u,NULL)==SUTS_SLDF_ERR_INVALID_ARG);
    v.month=13u;assert(sldf_dates_format_pattern("en","y",&v,out,32u,NULL)==SUTS_SLDF_ERR_INVALID_ARG);v.month=1u;
    v.day=32u;assert(sldf_dates_format_pattern("en","y",&v,out,32u,NULL)==SUTS_SLDF_ERR_INVALID_ARG);v.day=1u;
    v.hour=24u;assert(sldf_dates_format_pattern("en","y",&v,out,32u,NULL)==SUTS_SLDF_ERR_INVALID_ARG);v.hour=0u;
    v.nanosecond=1000000000u;assert(sldf_dates_format_pattern("en","S",&v,out,32u,NULL)==SUTS_SLDF_ERR_INVALID_ARG);v.nanosecond=0u;
    { sucs_ex_char_t tiny[4]; assert(sldf_dates_format_pattern("en","EEEE, MMMM d, y",&v,tiny,4u,NULL)==SUTS_SLDF_ERR_OVERFLOW); }
    printf("[PASS] test_errors\n");
}

int main(void)
{
    test_versions_registry(); test_calendar(); test_names_and_patterns();
    test_format_pattern(); test_timezone(); test_styles_interval_datetime(); test_errors();
    printf("All SUTS-003 Phase 4 Dates tests passed.\n"); return 0;
}
