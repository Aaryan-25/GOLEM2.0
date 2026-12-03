# The Lab's mixing: two brains of the same shape, weight by weight (A*share + B*(1-share)).
# Use: python mix.py A-FOLDER B-FOLDER SHARE   (writes the mix next to the runs: /home/.lab/mixes/A+B-SHARE)
import os, sys
import torch
from transformers import AutoModelForCausalLM, AutoTokenizer
a, b, share = sys.argv[1], sys.argv[2], float(sys.argv[3])
A = AutoModelForCausalLM.from_pretrained(a); B = AutoModelForCausalLM.from_pretrained(b).state_dict()
sd = A.state_dict()
for k, v in sd.items():
    if k not in B or B[k].shape != v.shape: sys.exit("Different shapes (%s): these two brains cannot mix." % k)
    if v.is_floating_point(): sd[k] = v * share + B[k] * (1 - share)
A.load_state_dict(sd)
out = os.path.join(os.environ.get("HOME", "/home/.lab"), "mixes", "%s+%s-%s" % (os.path.basename(a.rstrip("/")), os.path.basename(b.rstrip("/")), share))
A.save_pretrained(out); AutoTokenizer.from_pretrained(a).save_pretrained(out); print("Mixed: " + out)
