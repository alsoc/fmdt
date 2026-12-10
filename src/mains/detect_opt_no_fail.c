#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <nrc2.h>

#include "fmdt/args.h"
#include "fmdt/tools.h"
#include "fmdt/macros.h"

#include "fmdt/CCL.h"
#include "fmdt/features.h"
#include "fmdt/kNN.h"
#include "fmdt/motion.h"
#include "fmdt/threshold.h"
#include "fmdt/tracking.h"
#include "fmdt/video.h"
#include "fmdt/image.h"
#include "fmdt/version.h"
#include "fmdt/framebuffer.h"

int main(int argc, char** argv) {
    // default values
    char* def_p_vid_in_path = NULL;
    int def_p_vid_in_start = 0;
    int def_p_vid_in_stop = 0;
    int def_p_vid_in_skip = 0;
    int def_p_vid_in_loop = 1;
    int def_p_vid_in_threads = 0;
    char def_p_vid_in_dec[16] = "FFMPEG-IO";
    char def_p_vid_in_dec_hw[16] = "NONE";
    char* def_p_vid_in_opt = NULL;
    char def_p_ccl_impl[16] = "LSLH";
    int def_p_ccl_hyst_lo = 55;
    int def_p_ccl_hyst_hi = 80;
    char* def_p_ccl_fra_path = NULL;
    int def_p_mrp_s_min = 3;
    int def_p_mrp_s_max = 1000;
    int def_p_knn_k = 3;
    int def_p_knn_d = 10;
    float def_p_knn_s = 0.125f;
    int def_p_trk_ext_d = 5;
    int def_p_trk_ext_o = 3;
    float def_p_trk_angle = 20;
    int def_p_trk_star_min = 15;
    int def_p_trk_meteor_min = 3;
    int def_p_trk_meteor_max = 100;
    float def_p_trk_ddev = 4.f;
    float def_p_trk_ell_min = 0.f;
    char* def_p_trk_roi_path = NULL;
    char* def_p_log_path = NULL;
    int def_p_cca_roi_max1 = 65535; // Maximum number of RoIs before `features_merge_CCL_HI` selection.
    int def_p_cca_roi_max2 = 400; // Maximum number of RoIs after `features_merge_CCL_HI` selection.
    char* def_p_vid_out_path = NULL;
    char* def_p_vid_out_codec = NULL;
    char* def_p_vid_out_opt = NULL;
    char* def_p_vid_ext_path = NULL;
    int def_p_vid_ext_margin = 0;

    // help
    if (args_find(argc, argv, "--help,-h")) {
        fprintf(stderr,
                "  --vid-in-path       Path to video file or to an images sequence                            [%s]\n",
                def_p_vid_in_path ? def_p_vid_in_path : "NULL");
        fprintf(stderr,
                "  --vid-in-start      Start frame id (included) in the video                                 [%d]\n",
                def_p_vid_in_start);
        fprintf(stderr,
                "  --vid-in-stop       Stop frame id (included) in the video (if set to 0, read entire video) [%d]\n",
                def_p_vid_in_stop);
        fprintf(stderr,
                "  --vid-in-skip       Number of frames to skip                                               [%d]\n",
                def_p_vid_in_skip);
        fprintf(stderr,
                "  --vid-in-buff       Bufferize all the video in global memory before executing the chain        \n");
        fprintf(stderr,
                "  --vid-in-loop       Number of times the video is read in loop                              [%d]\n",
                def_p_vid_in_loop);
        fprintf(stderr,
                "  --vid-in-threads    Select the number of threads to use to decode video input (in ffmpeg)  [%d]\n",
                def_p_vid_in_threads);
        fprintf(stderr,
                "  --vid-in-dec        Select video decoder ('FFMPEG-IO', 'RAW-STREAM' or 'VCODECS-IO')       [%s]\n",
                def_p_vid_in_dec);
        fprintf(stderr,
                "  --vid-in-dec-hw     Select video decoder hardware acceleration ('NONE', 'NVDEC', 'VIDTB')  [%s]\n",
                def_p_vid_in_dec_hw);
        fprintf(stderr,
                "  --vid-in-dbg        Print ffmpeg command line                                                  \n");
        fprintf(stderr,
                "  --vid-in-opt        Add ffmpeg options to decode input video sequence                      [%s]\n",
                def_p_vid_in_opt ? def_p_vid_in_opt : "NULL");
        fprintf(stderr,
                "  --ccl-impl          Select the CCL implementation to use ('LSLH' or 'LSLM')                [%s]\n",
                def_p_ccl_impl);
        fprintf(stderr,
                "  --ccl-hyst-lo       Minimum light intensity for hysteresis threshold (grayscale [0;255])   [%d]\n",
                def_p_ccl_hyst_lo);
        fprintf(stderr,
                "  --ccl-hyst-hi       Maximum light intensity for hysteresis threshold (grayscale [0;255])   [%d]\n",
                def_p_ccl_hyst_hi);
        fprintf(stderr,
                "  --ccl-fra-path      Path of the files for CC debug frames                                  [%s]\n",
                def_p_ccl_fra_path ? def_p_ccl_fra_path : "NULL");
#ifdef FMDT_OPENCV_LINK
        fprintf(stderr,
                "  --ccl-fra-id        Show the RoI/CC ids on the ouptut CC frames                                \n");
#endif
        fprintf(stderr,
                "  --cca-mag           Enable magnitude and saturation counter computations                       \n");
        fprintf(stderr,
                "  --cca-ell           Enable ellipse features computation                                        \n");
        fprintf(stderr,
                "  --cca-roi-max1      Maximum number of RoIs before hysteresis                               [%d]\n",
                def_p_cca_roi_max1);
        fprintf(stderr,
                "  --cca-roi-max2      Maximum number of RoIs after hysteresis                                [%d]\n",
                def_p_cca_roi_max2);
        fprintf(stderr,
                "  --mrp-s-min         Minimum surface of the CCs in pixels                                   [%d]\n",
                def_p_mrp_s_min);
        fprintf(stderr,
                "  --mrp-s-max         Maxumum surface of the CCs in pixels                                   [%d]\n",
                def_p_mrp_s_max);
        fprintf(stderr,
                "  --knn-k             Maximum number of neighbors considered in k-NN algorithm               [%d]\n",
                def_p_knn_k);
        fprintf(stderr,
                "  --knn-d             Maximum distance in pixels between two images (in k-NN)                [%d]\n",
                def_p_knn_d);
        fprintf(stderr,
                "  --knn-s             Minimum surface ratio to match two CCs in k-NN                         [%f]\n",
                def_p_knn_s);
        fprintf(stderr,
                "  --mtn-no-reg        Disable image registration (for ground detection)                         \n");
        fprintf(stderr,
                "  --trk-ext-d         Search radius in pixels for CC extrapolation (piece-wise tracking)     [%d]\n",
                def_p_trk_ext_d);
        fprintf(stderr,
                "  --trk-ext-o         Maximum number of frames to extrapolate (linear) for lost objects      [%d]\n",
                def_p_trk_ext_o);
        fprintf(stderr,
                "  --trk-angle         Tracking max angle between two meteors at t-1 and t (in degree)        [%f]\n",
                def_p_trk_angle);
        fprintf(stderr,
                "  --trk-star-min      Minimum number of frames required to track a star                      [%d]\n",
                def_p_trk_star_min);
        fprintf(stderr,
                "  --trk-meteor-min    Minimum number of frames required to track a meteor                    [%d]\n",
                def_p_trk_meteor_min);
        fprintf(stderr,
                "  --trk-meteor-max    Maximum number of frames required to track a meteor                    [%d]\n",
                def_p_trk_meteor_max);
        fprintf(stderr,
                "  --trk-ddev          Multiplication factor of the standard deviation (CC error has to be        \n");
        fprintf(stderr,
                "                      higher than `ddev` x `std dev` to be considered in movement)           [%f]\n",
                def_p_trk_ddev);
        fprintf(stderr,
                "  --trk-ell-min       Minimum ellipse ratio to be considered as a meteor (0 = not used)      [%f]\n",
                def_p_trk_ell_min);
        fprintf(stderr,
                "  --trk-all           Tracks all object types (star, meteor or noise)                            \n");
        fprintf(stderr,
                "  --trk-no-angle      Disable angle criterion for meteor classification                          \n");
        fprintf(stderr,
                "  --trk-no-dir        Disable direction criterion for meteor classification                      \n");
        fprintf(stderr,
                "  --trk-roi-path      Path to the file containing the RoI ids for each track                 [%s]\n",
                def_p_trk_roi_path ? def_p_trk_roi_path : "NULL");
        fprintf(stderr,
                "  --log-path          Path of the output statistics, only required for debugging purpose     [%s]\n",
                def_p_log_path ? def_p_log_path : "NULL");
        fprintf(stderr,
                "  --log-hexa          Print float values in hexadecimal in the logs                              \n");
        fprintf(stderr,
                "  --log-trk-end       Write the tracks table only once, in the log of the last frame (instead of \n"
                "                      in every frame log: required for long runs, compatible with fmdt-log-parser)\n");
        fprintf(stderr,
                "  --vid-out-path      Path to video file or to an images sequence to write the output        [%s]\n",
                def_p_vid_out_path ? def_p_vid_out_path : "NULL");
        fprintf(stderr,
                "  --vid-out-play      Show the output video in a SDL window                                      \n");
#ifdef FMDT_OPENCV_LINK
        fprintf(stderr,
                "  --vid-out-id        Draw the track ids on the ouptut video                                     \n");
        fprintf(stderr,
                "  --vid-out-frameid   Draw the frame id on the ouptut video                                      \n");
        fprintf(stderr,
                "  --vid-out-legend    Draw the legend on the ouptut video                                        \n");
#endif
        fprintf(stderr,
                "  --vid-out-no-bb     Do not draw the bounding boxes on the ouptut video                         \n");
        fprintf(stderr,
                "  --vid-out-dbg       Print ffmpeg command line                                                  \n");
        fprintf(stderr,
                "  --vid-out-codec     Specify ffmpeg codec to encode output video sequence                   [%s]\n",
                def_p_vid_out_codec ? def_p_vid_out_codec : "NULL");
        fprintf(stderr,
                "  --vid-out-opt       Add ffmpeg options to encode output video sequence                     [%s]\n",
                def_p_vid_out_opt ? def_p_vid_out_opt : "NULL");
        fprintf(stderr,
                "  --vid-out-color     Write the output in color (if the input is)                                \n");
        fprintf(stderr,
                "  --vid-ext-path      Path to video files or to image sequences to extract each meteor       [%s]\n",
                def_p_vid_ext_path ? def_p_vid_ext_path : "NULL");
        fprintf(stderr,
                "  --vid-ext-margin    Number of frames added before and after each extracted meteor          [%d]\n",
                def_p_vid_ext_margin);
        fprintf(stderr,
                "  --help, -h          This help                                                                  \n");
        fprintf(stderr,
                "  --version, -v       Print the version                                                          \n");
        exit(1);
    }

    // version
    if (args_find(argc, argv, "--version,-v")) {
        version_print("detect-opt-no-fail");
        exit(0);
    }

    // parse arguments
    const char* p_vid_in_path = args_find_char(argc, argv, "--vid-in-path,--in-video", def_p_vid_in_path);
    const int p_vid_in_start = args_find_int_min(argc, argv, "--vid-in-start,--fra-start", def_p_vid_in_start, 0);
    const int p_vid_in_stop = args_find_int_min(argc, argv, "--vid-in-stop,--fra-end", def_p_vid_in_stop, 0);
    const int p_vid_in_skip = args_find_int_min(argc, argv, "--vid-in-skip,--fra-skip", def_p_vid_in_skip, 0);
    const int p_vid_in_buff = args_find(argc, argv, "--vid-in-buff,--video-buff");
    const int p_vid_in_loop = args_find_int_min(argc, argv, "--vid-in-loop,--video-loop", def_p_vid_in_loop, 1);
    const int p_vid_in_threads = args_find_int_min(argc, argv, "--vid-in-threads,--ffmpeg-threads", def_p_vid_in_threads, 0);
    const char* p_vid_in_dec = args_find_char(argc, argv, "--vid-in-dec", def_p_vid_in_dec);
    const char* p_vid_in_dec_hw = args_find_char(argc, argv, "--vid-in-dec-hw", def_p_vid_in_dec_hw);
    const int p_vid_in_dbg = args_find(argc, argv, "--vid-in-dbg");
    const char* p_vid_in_opt = args_find_char(argc, argv, "--vid-in-opt", def_p_vid_in_opt);
    const char* p_ccl_impl = args_find_char(argc, argv, "--ccl-impl", def_p_ccl_impl);
    const int p_ccl_hyst_lo = args_find_int_min_max(argc, argv, "--ccl-hyst-lo,--light-min", def_p_ccl_hyst_lo, 0, 255);
    const int p_ccl_hyst_hi = args_find_int_min_max(argc, argv, "--ccl-hyst-hi,--light-max", def_p_ccl_hyst_hi, 0, 255);
    const char* p_ccl_fra_path = args_find_char(argc, argv, "--ccl-fra-path,--out-frames", def_p_ccl_fra_path);
#ifdef FMDT_OPENCV_LINK
    const int p_ccl_fra_id = args_find(argc, argv, "--ccl-fra-id,--show-id");
#else
    const int p_ccl_fra_id = 0;
#endif
    const int p_cca_mag = args_find(argc, argv, "--cca-mag");
    const int p_cca_ell = args_find(argc, argv, "--cca-ell");
    const int p_cca_roi_max1 = args_find_int_min(argc, argv, "--cca-roi-max1", def_p_cca_roi_max1, 0);
    const int p_cca_roi_max2 = args_find_int_min(argc, argv, "--cca-roi-max2", def_p_cca_roi_max2, 0);
    const int p_mrp_s_min = args_find_int_min(argc, argv, "--mrp-s-min,--surface-min", def_p_mrp_s_min, 0);
    const int p_mrp_s_max = args_find_int_min(argc, argv, "--mrp-s-max,--surface-max", def_p_mrp_s_max, 0);
    const int p_knn_k = args_find_int_min(argc, argv, "--knn-k,-k", def_p_knn_k, 0);
    const int p_knn_d = args_find_int_min(argc, argv, "--knn-d,--max-dist", def_p_knn_d, 0);
    const float p_knn_s = args_find_float_min_max(argc, argv, "--knn-s,--min-ratio-s", def_p_knn_s, 0.f, 1.f);
    const int p_mtn_no_reg = args_find(argc, argv, "--mtn-no-reg,--gnd-detect");
    const int p_trk_ext_d = args_find_int_min(argc, argv, "--trk-ext-d,--r-extrapol", def_p_trk_ext_d, 0);
    const int p_trk_ext_o = args_find_int_min_max(argc, argv, "--trk-ext-o,--extrapol-order", def_p_trk_ext_o, 0, 255);
    const float p_trk_angle = args_find_float_min_max(argc, argv, "--trk-angle,--angle-max", def_p_trk_angle, 0.f, 360.f);
    const int p_trk_star_min = args_find_int_min(argc, argv, "--trk-star-min,--fra-star-min", def_p_trk_star_min, 2);
    const int p_trk_meteor_min = args_find_int_min(argc, argv, "--trk-meteor-min,--fra-meteor-min", def_p_trk_meteor_min, 2);
    const int p_trk_meteor_max = args_find_int_min(argc, argv, "--trk-meteor-max,--fra-meteor-max", def_p_trk_meteor_max, 2);
    const float p_trk_ddev = args_find_float_min(argc, argv, "--trk-ddev,--diff-dev", def_p_trk_ddev, 0.f);
    const float p_trk_ell_min = args_find_float_min(argc, argv, "--trk-ell-min", def_p_trk_ell_min, 0.f);
    const int p_trk_all = args_find(argc, argv, "--trk-all,--track-all");
    const int p_trk_no_angle = args_find(argc, argv, "--trk-no-angle");
    const int p_trk_no_dir = args_find(argc, argv, "--trk-no-dir");
    const char* p_trk_roi_path = args_find_char(argc, argv, "--trk-roi-path", def_p_trk_roi_path);
    const char* p_log_path = args_find_char(argc, argv, "--log-path,--out-stats", def_p_log_path);
    const int p_log_hexa = args_find(argc, argv, "--log-hexa");
    const int p_log_trk_end = args_find(argc, argv, "--log-trk-end");
    const char* p_vid_out_path = args_find_char(argc, argv, "--vid-out-path", def_p_vid_out_path);
    const int p_vid_out_play = args_find(argc, argv, "--vid-out-play");
#ifdef FMDT_OPENCV_LINK
    const int p_vid_out_id = args_find(argc, argv, "--vid-out-id");
    const int p_vid_out_frameid = args_find(argc, argv, "--vid-out-frameid");
    const int p_vid_out_legend = args_find(argc, argv, "--vid-out-legend");
#else
    const int p_vid_out_id = 0;
    const int p_vid_out_frameid = 0;
    const int p_vid_out_legend = 0;
#endif
    const int p_vid_out_no_bb = args_find(argc, argv, "--vid-out-no-bb");
    const int p_vid_out_dbg = args_find(argc, argv, "--vid-out-dbg");
    const char* p_vid_out_codec = args_find_char(argc, argv, "--vid-out-codec", def_p_vid_out_codec);
    const char* p_vid_out_opt = args_find_char(argc, argv, "--vid-out-opt", def_p_vid_out_opt);
    const int p_vid_out_color = args_find(argc, argv, "--vid-out-color");
    const char* p_vid_ext_path     = args_find_char(argc, argv, "--vid-ext-path", def_p_vid_ext_path);
    const int p_vid_ext_margin     = args_find_int_min(argc, argv, "--vid-ext-margin", def_p_vid_ext_margin, 0);

    // heading display
    printf("#  ---------------------\n");
    printf("# |          ----*      |\n");
    printf("# | --* FMDT-DETECT --* |\n");
    printf("# |   -------*          |\n");
    printf("#  ---------------------\n");
    printf("#\n");
    printf("# Parameters:\n");
    printf("# -----------\n");
    printf("#  * vid-in-path      = %s\n", p_vid_in_path);
    printf("#  * vid-in-start     = %d\n", p_vid_in_start);
    printf("#  * vid-in-stop      = %d\n", p_vid_in_stop);
    printf("#  * vid-in-skip      = %d\n", p_vid_in_skip);
    printf("#  * vid-in-buff      = %d\n", p_vid_in_buff);
    printf("#  * vid-in-loop      = %d\n", p_vid_in_loop);
    printf("#  * vid-in-threads   = %d\n", p_vid_in_threads);
    printf("#  * vid-in-dec       = %s\n", p_vid_in_dec);
    printf("#  * vid-in-dec-hw    = %s\n", p_vid_in_dec_hw);
    printf("#  * vid-in-dbg       = %d\n", p_vid_in_dbg);
    printf("#  * vid-in-opt       = %s\n", p_vid_in_opt);
    printf("#  * ccl-impl         = %s\n", p_ccl_impl);
    printf("#  * ccl-hyst-lo      = %d\n", p_ccl_hyst_lo);
    printf("#  * ccl-hyst-hi      = %d\n", p_ccl_hyst_hi);
    printf("#  * ccl-fra-path     = %s\n", p_ccl_fra_path);
#ifdef FMDT_OPENCV_LINK
    printf("#  * ccl-fra-id       = %d\n", p_ccl_fra_id);
#endif
    printf("#  * cca-mag          = %d\n", p_cca_mag);
    printf("#  * cca-ell          = %d\n", p_cca_ell);
    printf("#  * cca-roi-max1     = %d\n", p_cca_roi_max1);
    printf("#  * cca-roi-max2     = %d\n", p_cca_roi_max2);
    printf("#  * mrp-s-min        = %d\n", p_mrp_s_min);
    printf("#  * mrp-s-max        = %d\n", p_mrp_s_max);
    printf("#  * knn-k            = %d\n", p_knn_k);
    printf("#  * knn-d            = %d\n", p_knn_d);
    printf("#  * knn-s            = %1.3f\n", p_knn_s);
    printf("#  * mtn-no-reg       = %d\n", p_mtn_no_reg);
    printf("#  * trk-ext-d        = %d\n", p_trk_ext_d);
    printf("#  * trk-ext-o        = %d\n", p_trk_ext_o);
    printf("#  * trk-angle        = %f\n", p_trk_angle);
    printf("#  * trk-star-min     = %d\n", p_trk_star_min);
    printf("#  * trk-meteor-min   = %d\n", p_trk_meteor_min);
    printf("#  * trk-meteor-max   = %d\n", p_trk_meteor_max);
    printf("#  * trk-ddev         = %4.2f\n", p_trk_ddev);
    printf("#  * trk-ell-min      = %f\n", p_trk_ell_min);
    printf("#  * trk-all          = %d\n", p_trk_all);
    printf("#  * trk-no-angle     = %d\n", p_trk_no_angle);
    printf("#  * trk-no-dir       = %d\n", p_trk_no_dir);
    printf("#  * trk-roi-path     = %s\n", p_trk_roi_path);
    printf("#  * log-path         = %s\n", p_log_path);
    printf("#  * log-hexa         = %d\n", p_log_hexa);
    printf("#  * log-trk-end      = %d\n", p_log_trk_end);
    printf("#  * vid-out-path     = %s\n", p_vid_out_path);
    printf("#  * vid-out-play     = %d\n", p_vid_out_play);
#ifdef FMDT_OPENCV_LINK
    printf("#  * vid-out-id       = %d\n", p_vid_out_id);
    printf("#  * vid-out-frameid  = %d\n", p_vid_out_frameid);
    printf("#  * vid-out-legend   = %d\n", p_vid_out_legend);
#endif
    printf("#  * vid-out-no-bb    = %d\n", p_vid_out_no_bb);
    printf("#  * vid-out-dbg      = %d\n", p_vid_out_dbg);
    printf("#  * vid-out-codec    = %s\n", p_vid_out_codec);
    printf("#  * vid-out-opt      = %s\n", p_vid_out_opt);
    printf("#  * vid-out-color    = %d\n", p_vid_out_color);
    printf("#  * vid-ext-path     = %s\n", p_vid_ext_path);
    printf("#  * vid-ext-margin   = %d\n", p_vid_ext_margin);
    printf("#\n");

    // arguments checking
    if (!p_vid_in_path) {
        fprintf(stderr, "(EE) '--vid-in-path' is missing\n");
        exit(1);
    }
    if (p_trk_meteor_max < p_trk_meteor_min) {
        fprintf(stderr, "(EE) '--trk-meteor-max' has to be bigger than '--trk-meteor-min'\n");
        exit(1);
    }
    if (p_vid_in_stop && p_vid_in_stop < p_vid_in_start) {
        fprintf(stderr, "(EE) '--vid-in-stop' has to be higher than '--vid-in-start'\n");
        exit(1);
    }
    if (p_ccl_hyst_lo > p_ccl_hyst_hi) {
        fprintf(stderr, "(EE) '--ccl-hyst-hi' has to be higher than '--ccl-hyst-lo'\n");
        exit(1);
    }
#ifdef FMDT_OPENCV_LINK
    if (p_ccl_fra_id && !p_ccl_fra_path)
        fprintf(stderr, "(WW) '--ccl-fra-id' has to be combined with the '--ccl-fra-path' parameter\n");
#endif
    if (p_cca_mag && !p_log_path)
        fprintf(stderr, "(WW) '--cca-mag' has to be combined with the '--log-path' parameter\n");
    if (p_cca_ell && !p_log_path && !p_trk_ell_min)
        fprintf(stderr, "(WW) '--cca-ell' has to be combined with the '--log-path' or the '--trk-ell-min' parameter\n");
    if (p_trk_ell_min && !p_cca_ell)
        fprintf(stderr, "(WW) '--trk-ell-min' has no effect without the '--cca-ell' parameter\n");

    // --------------------------------------- //
    // -- VIDEO ALLOCATION & INITIALISATION -- //
    // --------------------------------------- //

    TIME_POINT(start_alloc_init);
    int i0, i1, j0, j1; // image dimension (i0 = y_min, i1 = y_max, j0 = x_min, j1 = x_max)
    video_reader_t* video = video_reader_alloc_init(p_vid_in_path, p_vid_in_start, p_vid_in_stop, p_vid_in_skip,
                                                    p_vid_in_buff, p_vid_in_threads, video_str_to_enum(p_vid_in_dec),
                                                    video_hwaccel_str_to_enum(p_vid_in_dec_hw), PIXFMT_GRAY8,
                                                    p_vid_in_dbg, p_vid_in_opt, &i0, &i1, &j0, &j1);
    video->loop_size = (size_t)(p_vid_in_loop);
    video_writer_t* video_writer = NULL;
    img_data_t* img_data = NULL;
    const int draw_validation = 0;
    const size_t n_threads = 1;
    if (p_ccl_fra_path) {
        img_data = image_gs_alloc((i1 - i0) + 1, (j1 - j0) + 1);
        video_writer = video_writer_alloc_init(p_ccl_fra_path, p_vid_in_start, n_threads, (i1 - i0) + 1, (j1 - j0) + 1,
                                               PIXFMT_GRAY8, VCDC_FFMPEG_IO, 0, 0, NULL, NULL);
    }

    framebuffer_data_t* framebuffer = NULL;
    video_reader_t* video_color = NULL;
    if (p_vid_out_path || p_vid_out_play || p_vid_ext_path) {
        // the frame buffer delays the output frames: the tracks are known (and classified) before their frames are
        // written; `--vid-ext-margin` frames more are needed to start the meteor sequences before the meteors
        const size_t fb_size = MAX(p_trk_star_min, p_trk_meteor_min + p_trk_meteor_max) +
                               (p_vid_ext_path ? (size_t)p_vid_ext_margin : 0);
        framebuffer = framebuffer_alloc_init(fb_size, (i1 - i0) + 1,
                                             (j1 - j0) + 1, p_vid_in_skip, PIXFMT_RGB24, p_cca_roi_max2);
        if(p_vid_out_color)
            video_color = video_reader_alloc_init(p_vid_in_path, p_vid_in_start, p_vid_in_stop, p_vid_in_skip,
                                                  p_vid_in_buff, p_vid_in_threads, video_str_to_enum(p_vid_in_dec),
                                                  video_hwaccel_str_to_enum(p_vid_in_dec_hw), PIXFMT_RGB24,
                                                  p_vid_in_dbg, p_vid_in_opt, &i0, &i1, &j0, &j1);
    }

    // --------------------- //
    // -- DATA ALLOCATION -- //
    // --------------------- //

    RoIs_t* RoIs_tmp = features_alloc_RoIs(p_cca_roi_max1, 1, 1, p_cca_mag, p_cca_ell);
    RoIs_t* RoIs0 = features_alloc_RoIs(p_cca_roi_max2, 1, 1, p_cca_mag, p_cca_ell);
    RoIs_t* RoIs1 = features_alloc_RoIs(p_cca_roi_max2, 1, 1, p_cca_mag, p_cca_ell);
    CCL_gen_data_t* ccl_data = CCL_alloc_data(CCL_str_to_enum(p_ccl_impl), i0, i1, j0, j1);
    kNN_data_t* knn_data = kNN_alloc_data(p_cca_roi_max2);
    tracking_data_t* tracking_data = tracking_alloc_data(MAX(p_trk_star_min, p_trk_meteor_min), p_cca_roi_max2);
    int b = 1; // image border
    uint8_t **I = ui8matrix(i0 - b, i1 + b, j0 - b, j1 + b); // grayscale input image
    uint8_t **IC = NULL; // RGB input image
    if (framebuffer)
        IC = (uint8_t**)rgb8matrix(i0, i1, j0, j1);
    uint8_t **IL = ui8matrix(i0 - b, i1 + b, j0 - b, j1 + b); // binary image (after threshold low)
    uint8_t **IH = ui8matrix(i0 - b, i1 + b, j0 - b, j1 + b); // binary image (after threshold high)
    uint32_t **L1 = ui32matrix(i0 - b, i1 + b, j0 - b, j1 + b); // labels (CCL)
    uint32_t **L2 = NULL; // labels (CCL + hysteresis)
    if (p_cca_mag || p_ccl_fra_path)
        L2 = ui32matrix(i0 - b, i1 + b, j0 - b, j1 + b);

    // ------------------------- //
    // -- DATA INITIALISATION -- //
    // ------------------------- //

    tracking_init_global_data();
    features_init_RoIs(RoIs_tmp);
    features_init_RoIs(RoIs0);
    features_init_RoIs(RoIs1);
    tracking_init_data(tracking_data);
    CCL_init_data(ccl_data);
    kNN_init_data(knn_data);
    zero_ui8matrix(I, i0 - b, i1 + b, j0 - b, j1 + b);
    zero_ui8matrix(IL, i0 - b, i1 + b, j0 - b, j1 + b);
    zero_ui32matrix(L1, i0 - b, i1 + b, j0 - b, j1 + b);
    zero_ui8matrix(IH, i0 - b, i1 + b, j0 - b, j1 + b);
    if (p_cca_mag || p_ccl_fra_path)
        zero_ui32matrix(L2, i0 - b, i1 + b, j0 - b, j1 + b);
    TIME_POINT(stop_alloc_init);
    printf("# Allocations and initialisations took %6.3f sec\n", TIME_ELAPSED_SEC(start_alloc_init, stop_alloc_init));

    if (framebuffer) {
        if (p_vid_out_play)
            frame_write_action_register(framebuffer, NULL, 0, n_threads, VCDC_FFMPEG_IO, 1, p_vid_out_dbg,
                                        p_vid_out_codec, p_vid_out_opt);
        if (p_vid_out_path)
            frame_write_action_register(framebuffer, p_vid_out_path, 0, n_threads, VCDC_FFMPEG_IO, 0, p_vid_out_dbg,
                                        p_vid_out_codec, p_vid_out_opt);
        if (p_vid_ext_path)
            frame_extract_action_register(framebuffer, p_vid_ext_path, 15, n_threads, VCDC_FFMPEG_IO,
                                          tracking_data, (size_t)p_vid_ext_margin);
        if (p_vid_out_frameid)
            frame_draw_id_action_register(framebuffer);
        if (p_vid_out_legend)
            frame_draw_legend_action_register(framebuffer, &draw_validation);
        if (!p_vid_out_no_bb)
            frame_draw_boxes_action_register(framebuffer, tracking_data, &p_vid_out_id);
    }

    // ---------------- //
    // -- PROCESSING -- //
    // ---------------- //

    printf("# The program is running...\n");
    size_t real_n_tracks = 0;
    unsigned n_frames = 0, n_stars = 0, n_meteors = 0, n_noise = 0;
    int cur_fra;
    TIME_POINT(start_compute);
    int last_fra = -1; // last processed frame (used by `--log-trk-end`)
    char last_log_filename[1024] = "";
    while ((cur_fra = video_reader_get_frame(video, I, NULL)) != -1) {
        last_fra = cur_fra;
        fprintf(stderr, "(II) Frame n°%4d", cur_fra);

        motion_t motion_est1, motion_est2; // motion_est is initialized at 0 by default in C
        uint32_t n_assocs = 0;

        // step 1 + step 2: threshold low + CCL/CCA
        const uint8_t no_init_labels = 1; // increase CCL speed but requires to call
                                          // `features_labels_zero_init(..., L1)` after
        RoIs_tmp->_size = CCL_threshold_features_apply(ccl_data, (const uint8_t**)I, L1, p_ccl_hyst_lo, RoIs_tmp->basic,
                                                       RoIs_tmp->_max_size, no_init_labels);
        if (RoIs_tmp->_size <= RoIs_tmp->_max_size) {
            // step 3: hysteresis threshold & surface filtering (+ magnitude computations)
            // const uint8_t fast_out_labels = !p_ccl_fra_path; // no longer necessary because the
                                                                // `features_labels_zero_init(..., L2)` func is called
                                                                // later
            const uint8_t fast_out_labels = 1;
            RoIs1->_size = features_merge_CCL_HI_v3((const uint32_t**)L1, (const uint8_t**)I, L2, i0, i1, j0, j1,
                                                    RoIs_tmp->basic, RoIs_tmp->_size, p_mrp_s_min, p_mrp_s_max,
                                                    p_ccl_hyst_hi, fast_out_labels);
            features_labels_zero_init(RoIs_tmp->basic, RoIs_tmp->_size, L1);

            if (RoIs1->_size <= RoIs1->_max_size) {
                features_shrink(RoIs_tmp->basic, NULL, NULL, RoIs_tmp->_size, RoIs1->basic, NULL, NULL);
                if (p_cca_mag)
                    features_compute_magnitude((const uint8_t**)I, i0, i1, j0, j1, (const uint32_t**)L2, RoIs1->basic,
                                               RoIs1->magn, RoIs1->_size);
                if (p_cca_ell)
                    features_compute_ellipse(RoIs1->basic, RoIs1->elli, RoIs1->_size);

                // step 4: k-NN matching
                n_assocs = kNN_match(knn_data, RoIs0->basic, RoIs0->asso, RoIs0->_size, RoIs1->basic, RoIs1->asso,
                                     RoIs1->_size, p_knn_k, p_knn_d, p_knn_s);

                if (n_assocs) {
                    // step 5: motion estimation
                    if (p_mtn_no_reg)
                        motion_compute_without_registration(RoIs0->basic, RoIs1->basic, RoIs1->asso, RoIs1->motion,
                                                            RoIs1->_size, &motion_est1, &motion_est2);
                    else
                        motion_compute(RoIs0->basic, RoIs1->basic, RoIs1->asso, RoIs1->motion, RoIs1->_size,
                                       &motion_est1, &motion_est2);
                }
            }
        }
        else {
            // zero all L1 image of labels
            for (int i = i0; i <= i1; i++)
                memset(L1[i], 0, sizeof(uint32_t) * ((j1 - j0) + 1));
        }

        // step 6: tracking
        tracking_perform(tracking_data, RoIs1, cur_fra, &motion_est2, p_trk_ext_d, p_trk_angle, p_trk_ddev, p_trk_all,
                         p_trk_star_min, p_trk_meteor_min, p_trk_meteor_max, p_trk_roi_path != NULL || framebuffer,
                         p_trk_ext_o, p_knn_s, p_trk_ell_min, !p_trk_no_angle, !p_trk_no_dir);

        // save frames (CCs)
        if (img_data && RoIs_tmp->_size <= RoIs_tmp->_max_size && RoIs1->_size <= RoIs1->_max_size) {
            image_gs_draw_labels(img_data, (const uint32_t**)L2, RoIs1->basic, RoIs1->_size, p_ccl_fra_id);
            video_writer_save_frame(video_writer, (const uint8_t**)image_gs_get_pixels_2d(img_data));
        }
        if ((p_cca_mag || p_ccl_fra_path) && RoIs_tmp->_size <= RoIs_tmp->_max_size)
            features_labels_zero_init(RoIs1->basic, RoIs1->_size, L2);

        // save stats
        if (p_log_path) {
            tools_create_folder(p_log_path);
            char filename[1024];
            if (p_log_hexa)
                snprintf(filename, sizeof(filename), "%s/%05d_hexa.txt", p_log_path, cur_fra);
            else
                snprintf(filename, sizeof(filename), "%s/%05d.txt", p_log_path, cur_fra);
            FILE* f = fopen(filename, "w");
            if (f == NULL) {
                fprintf(stderr, "(EE) error while opening '%s'\n", filename);
                exit(1);
            }
            if (RoIs_tmp->_size <= RoIs_tmp->_max_size && RoIs1->_size <= RoIs1->_max_size) {
                int prev_fra = cur_fra > p_vid_in_start ? cur_fra - (p_vid_in_skip + 1) : -1;
                features_RoIs0_RoIs1_write(f, prev_fra, cur_fra, RoIs0->basic, RoIs0->magn, RoIs0->elli, RoIs0->_size,
                                           RoIs1->basic, RoIs1->magn, RoIs1->elli, RoIs1->_size, tracking_data->tracks,
                                           p_log_hexa);
                if (n_assocs && cur_fra > p_vid_in_start) {
                    fprintf(f, "#\n");
                    kNN_asso_conflicts_write(f, knn_data, RoIs0->basic, RoIs0->asso, RoIs0->_size, RoIs1->motion,
                                             RoIs1->_size, p_log_hexa);
                    fprintf(f, "#\n");
                    motion_write(f, &motion_est1, &motion_est2, p_log_hexa);
                }
            }
            if (cur_fra > p_vid_in_start && !p_log_trk_end) {
                fprintf(f, "#\n");
                tracking_tracks_write_full(f, tracking_data->tracks, p_log_hexa);
            }
            fclose(f);
            snprintf(last_log_filename, sizeof(last_log_filename), "%s", filename);
        }

        // display the result to the screen or write it into a video file
        if (framebuffer) {
            framebuffer_pop(framebuffer);

            if (video_color)
                video_reader_get_frame(video_color, NULL, IC);
            else
                image_convert_gray8_to_rgb24((const uint8_t**)I, i0, i1, j0, j1, IC);

            framebuffer_push(framebuffer, cur_fra, (const uint8_t**)IC, RoIs1->basic, RoIs1->_size);
        }

        // swap RoIs0 <-> RoIs1 for the next frame
        RoIs_t* tmp = RoIs0;
        RoIs0 = RoIs1;
        RoIs1 = tmp;

        RoIs1->_size = 0; // it is very important to set the size to `0` here, in case the computations of the `RoIs1`
                          // are skipped in the next frame
        n_frames++;
        real_n_tracks = tracking_count_objects(tracking_data->tracks, &n_stars, &n_meteors, &n_noise);

        TIME_POINT(stop_compute);
        fprintf(stderr, " -- Time = %6.3f sec", TIME_ELAPSED_SEC(start_compute, stop_compute));
        fprintf(stderr, " -- FPS = %4d", (int)(n_frames / (TIME_ELAPSED_SEC(start_compute, stop_compute))));
        fprintf(stderr, " -- Tracks = ['meteor': %3d, 'star': %3d, 'noise': %3d, 'total': %3lu]\r", n_meteors, n_stars,
                n_noise, (unsigned long)real_n_tracks);
        fflush(stderr);
    }
    TIME_POINT(stop_compute);
    fprintf(stderr, "\n");

    // `--log-trk-end`: append the final tracks table to the log of the last frame (read by fmdt-log-parser)
    if (p_log_path && p_log_trk_end && last_fra > p_vid_in_start && last_log_filename[0]) {
        FILE* f = fopen(last_log_filename, "a");
        if (f == NULL) {
            fprintf(stderr, "(EE) error while opening '%s'\n", last_log_filename);
            exit(1);
        }
        fprintf(f, "#\n");
        tracking_tracks_write_full(f, tracking_data->tracks, p_log_hexa);
        fclose(f);
    }

    if (p_trk_roi_path) {
        FILE* f = fopen(p_trk_roi_path, "w");
        if (f == NULL) {
            fprintf(stderr, "(EE) error while opening '%s'\n", p_trk_roi_path);
            exit(1);
        }
        tracking_tracks_RoIs_id_write(f, tracking_data->tracks);
        fclose(f);
    }
    tracking_tracks_write(stdout, tracking_data->tracks);

    printf("# Tracks statistics:\n");
    printf("# -> Processed frames = %4d\n", n_frames);
    printf("# -> Detected tracks = ['meteor': %3d, 'star': %3d, 'noise': %3d, 'total': %3lu]\n", n_meteors, n_stars,
           n_noise, (unsigned long)real_n_tracks);
    printf("# -> Took %6.3f seconds (avg %d FPS)\n", TIME_ELAPSED_SEC(start_compute, stop_compute),
           (int)(n_frames / (TIME_ELAPSED_SEC(start_compute, stop_compute))));

    // some frames have been buffered for the visualization, display or write these frames here
    if (framebuffer)
        framebuffer_flush(framebuffer);

    // ---------- //
    // -- FREE -- //
    // ---------- //

    free_ui8matrix(I, i0 - b, i1 + b, j0 - b, j1 + b);
    free_ui8matrix(IL, i0 - b, i1 + b, j0 - b, j1 + b);
    free_ui32matrix(L1, i0 - b, i1 + b, j0 - b, j1 + b);
    free_ui8matrix(IH, i0 - b, i1 + b, j0 - b, j1 + b);
    if (p_cca_mag || p_ccl_fra_path)
        free_ui32matrix(L2, i0 - b, i1 + b, j0 - b, j1 + b);
    features_free_RoIs(RoIs_tmp);
    features_free_RoIs(RoIs0);
    features_free_RoIs(RoIs1);
    video_reader_free(video);
    if (img_data) {
        image_gs_free(img_data);
        video_writer_free(video_writer);
    }
    if (framebuffer) {
        framebuffer_free(framebuffer);
        free_rgb8matrix((rgb8**)IC, i0, i1, j0, j1);
        if(video_color) {
            video_reader_free(video_color);
        }
    }

    CCL_free_data(ccl_data);
    kNN_free_data(knn_data);
    tracking_free_data(tracking_data);

    printf("# End of the program, exiting.\n");

    return EXIT_SUCCESS;
}
