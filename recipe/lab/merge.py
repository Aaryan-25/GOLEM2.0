# The Lab's "Make an Echo from this": the run's add-on (LoRA) is merged into its brain, and the brain is
# turned into the one-file kind Echo's engine reads (GGUF), with llama.cpp's own converter (in Echo's
# pack: lab-tools). In the Lab's room only. Use: python merge.py RUN-FOLDER CONVERTER-FOLDER
import os, subprocess, sys
from transformers import AutoModelForCausalLM, AutoTokenizer
run, tools = sys.argv[1], sys.argv[2]
S = {}
for line in open(os.path.join(run, "settings.txt")):
    if "=" in line and not line.startswith("#"): k, v = line.strip().split("=", 1); S[k] = v
merged = os.path.join(run, "merged")
if S.get("method") == "teacher":
    src = os.path.join(run, "student")
else:
    from peft import PeftModel
    model = PeftModel.from_pretrained(AutoModelForCausalLM.from_pretrained(S["brain"]), os.path.join(run, "adapter")).merge_and_unload()
    model.save_pretrained(merged); AutoTokenizer.from_pretrained(S["brain"]).save_pretrained(merged); src = merged
env = dict(os.environ, PYTHONPATH=os.path.join(tools, "gguf-py"))
r = subprocess.run([sys.executable, os.path.join(tools, "convert_hf_to_gguf.py"), src, "--outfile", os.path.join(run, "brain.gguf"), "--outtype", "f16"], env=env)
sys.exit(r.returncode)
