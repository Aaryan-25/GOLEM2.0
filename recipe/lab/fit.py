# The Lab's "will it fit?" check: memory and time for a run, against the Asus's card (4 GB) or the CPU.
# Use: python fit.py RUN-FOLDER     prints what it needs, whether it fits, and the memory-saving tricks
#                                   it would choose (smaller batch, 4-bit squeezing, saving memory by
#                                   recomputing, accumulating small batches).
import os, sys
run = sys.argv[1]; S = {}
for line in open(os.path.join(run, "settings.txt")):
    if "=" in line and not line.startswith("#"): k, v = line.strip().split("=", 1); S[k] = v
card_gb = float(S.get("card_gb", "4"))
method = S.get("method", "from-scratch")
if method == "from-scratch":
    L, D, T, B = (int(S.get(k, d)) for k, d in (("layers", 2), ("width", 64), ("block", 64), ("batch", 16)))
    params = L * 12 * D * D + 256 * D
    weights = params * 4 * 4 / 1e9                         # weights, gradients, two optimiser moments (float32)
    acts = B * T * D * L * 16 * 4 / 1e9
else:                                                      # light add-ons (LoRA / QLoRA) on a brain
    bp = float(S.get("brain_billions", "1.0")) * 1e9
    bits = 4 if method == "qlora" else 16
    weights = bp * bits / 8 / 1e9 + bp * 0.01 * 16 / 1e9      # the brain, squeezed or not, plus the small add-on
    acts = int(S.get("batch", 4)) * int(S.get("block", 512)) * 4096 * 2 * 2 / 1e9
    params = bp
need = weights + acts
tips = []
if need > card_gb and method == "lora": tips.append("use qlora (4-bit squeezing of the brain)")
if acts > card_gb / 2: tips.append("smaller batch with accumulation (same learning, less memory)")
if acts > card_gb / 4: tips.append("recompute instead of keeping (gradient checkpointing)")
steps = int(S.get("steps", 500))
print("Needs about %.2f GB (weights and learning %.2f GB, working memory %.2f GB); the card has %.0f GB." % (need, weights, acts, card_gb))
print("FITS" if need <= card_gb * 0.9 else "DOESN'T FIT as it is")
if tips: print("Memory-saving tricks it would use: " + "; ".join(tips))
print("Time: about %.0f minutes on the Asus's card (a rough guess)." % max(1, params * steps * 6 / 4e12 / 60))
