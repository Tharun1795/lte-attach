# ═══════════════════════════════════════════════════════════════════
#  LTE Attach Call Flow Simulator - Makefile
#  Industry-standard build system
# ═══════════════════════════════════════════════════════════════════

CC        = gcc
CFLAGS    = -Wall -Wextra -Werror -Wno-unused-parameter -std=c11 -g -O0
INCLUDES  = -Iinclude

# Source files organised by layer (just like in real protocol stacks)
SRCS      = src/main.c               \
            src/attach_flow.c         \
            src/common/utils.c        \
            src/rrc/rrc_handler.c     \
            src/nas/emm_handler.c     \
            src/esm/esm_handler.c     \
            src/mme/mme_handler.c

OBJS      = $(SRCS:.c=.o)
TARGET    = lte_attach_sim

# ─── Build targets ──────────────────────────────────────────────
.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	@echo "═══ Linking $(TARGET) ═══"
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $^
	@echo "═══ Build complete: ./$(TARGET) ═══"

%.o: %.c
	@echo "  CC  $<"
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	@echo "═══ Cleaning build artifacts ═══"
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)

# ─── Project structure display ──────────────────────────────────
tree:
	@echo "Project Structure:"
	@echo "lte_attach_flow/"
	@echo "├── include/"
	@echo "│   ├── lte_common.h      ← Common types, enums (TS 24.301)"
	@echo "│   ├── rrc_handler.h     ← RRC layer API (TS 36.331)"
	@echo "│   ├── emm_handler.h     ← EMM/NAS layer API (TS 24.301)"
	@echo "│   ├── esm_handler.h     ← ESM layer API (TS 24.301)"
	@echo "│   └── mme_handler.h     ← MME simulation API"
	@echo "├── src/"
	@echo "│   ├── main.c            ← Entry point"
	@echo "│   ├── attach_flow.c     ← Attach orchestrator (call flow)"
	@echo "│   ├── common/"
	@echo "│   │   └── utils.c       ← Utilities, logging, hex dump"
	@echo "│   ├── rrc/"
	@echo "│   │   └── rrc_handler.c ← RRC connection procedures"
	@echo "│   ├── nas/"
	@echo "│   │   └── emm_handler.c ← EMM attach/auth/security"
	@echo "│   ├── esm/"
	@echo "│   │   └── esm_handler.c ← ESM PDN/bearer management"
	@echo "│   └── mme/"
	@echo "│       └── mme_handler.c ← MME + S6a/S11/S5 simulation"
	@echo "└── Makefile"
