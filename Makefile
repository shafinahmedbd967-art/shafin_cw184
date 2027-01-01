# Shafin CW184 - build file
#   make          terminal version  (./cw184)
#   make test     run the engine tests
#   make web      WebAssembly engine for the website (needs Emscripten)

CC      = gcc
CFLAGS  = -std=c99 -D_DEFAULT_SOURCE -O2 -Wall -Wextra
ENGINE  = $(filter-out engine/api.c, $(wildcard engine/*.c))

EXPORTS = "['_cw_calc','_cw_format_ans','_cw_set','_cw_buffer','_cw_clear_all','_cw_set_var',\
'_cw_store_ans','_cw_get_vars','_cw_used_vars','_cw_solve','_cw_linear','_cw_poly','_cw_stats',\
'_cw_stat_estimate','_cw_matrix_set','_cw_matrix_get','_cw_history','_cw_history_clear','_cw_constants','_cw_eval_quiet',\
'_cw_vector_set','_cw_vector_get','_cw_dist','_cw_ineq','_cw_ratio','_cw_table','_cw_ss_set','_cw_ss_fill','_cw_ss_copy',\
'_cw_ss_recalc','_cw_ss_clear','_cw_ss_get','_cw_units_list','_cw_stats_multi','_cw_stats_multi_predict']"

cw184: $(ENGINE) cli/main.c engine/cw.h engine/internal.h
	$(CC) $(CFLAGS) $(ENGINE) cli/main.c -o cw184 -lm

test: $(ENGINE) tests/test_engine.c
	$(CC) $(CFLAGS) $(ENGINE) tests/test_engine.c -o test_engine -lm
	./test_engine

web: $(ENGINE) engine/api.c
	emcc -O2 -std=c99 -D_DEFAULT_SOURCE $(ENGINE) engine/api.c -o web/engine.js --no-entry \
	  -sMODULARIZE=1 -sEXPORT_NAME=CWEngine -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 -sTOTAL_STACK=8388608 \
	  -sEXPORTED_FUNCTIONS=$(EXPORTS) -sEXPORTED_RUNTIME_METHODS="['cwrap','setValue','getValue']"

clean:
	rm -f cw184 cw184.exe test_engine test_engine.exe

.PHONY: test web clean
