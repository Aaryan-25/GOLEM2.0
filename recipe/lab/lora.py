# The Lab's light add-ons: LoRA (a small add-on learned on top of a brain) or QLoRA (the same, with the
# brain squeezed to 4 bits so it fits the Asus's 4 GB card). Hugging Face's open tools, in the Lab's room.
# Use: python lora.py RUN-FOLDER   settings: brain=FOLDER (a Hugging Face brain on disk), data=FILE
#      (one example per line), method=lora|qlora, steps, lr, rank, seed, batch, block
# Writes curve.csv, samples.txt, the add-on (adapter/), results.txt, like tiny.py.
import os, sys, time
import torch
from transformers import AutoModelForCausalLM, AutoTokenizer
from peft import LoraConfig, get_peft_model
run = sys.argv[1]; S = {"method": "lora", "steps": "200", "lr": "0.0002", "rank": "8", "seed": "1", "batch": "4", "block": "256"}
for line in open(os.path.join(run, "settings.txt")):
    if "=" in line and not line.startswith("#"): k, v = line.strip().split("=", 1); S[k] = v
torch.manual_seed(int(S["seed"]))
kw = {}
if S["method"] == "qlora":
    from transformers import BitsAndBytesConfig
    kw["quantization_config"] = BitsAndBytesConfig(load_in_4bit=True, bnb_4bit_compute_dtype=torch.float16, bnb_4bit_quant_type="nf4")
tok = AutoTokenizer.from_pretrained(S["brain"]); tok.pad_token = tok.pad_token or tok.eos_token
model = AutoModelForCausalLM.from_pretrained(S["brain"], **kw)
model = get_peft_model(model, LoraConfig(r=int(S["rank"]), lora_alpha=2 * int(S["rank"]), task_type="CAUSAL_LM"))
dev = next(model.parameters()).device
if len(sys.argv) > 2 and sys.argv[2] == "say":              # an answer from the brain with this run's add-on
    from peft import PeftModel
    model = PeftModel.from_pretrained(AutoModelForCausalLM.from_pretrained(S["brain"], **kw), os.path.join(run, "adapter")); model.eval()
    enc = tok([sys.argv[3]], return_tensors="pt").to(next(model.parameters()).device)
    out = model.generate(**enc, max_new_tokens=80, do_sample=False)
    print(tok.decode(out[0][enc["input_ids"].shape[1]:], skip_special_tokens=True).strip()); sys.exit(0)
data = S["data"] if os.path.isabs(S["data"]) else os.path.join(run, S["data"])
if S["method"] == "feedback":     # learning from my thumbs: the 👍 answers (votes.tsv: up/down TAB text); 👎 only counted for now
    data = os.path.join(run, "votes.tsv")
    lines = [l.split("\t", 1)[1].strip() for l in open(data, encoding="utf-8") if l.startswith("up\t")]
    if len(lines) < 5: sys.exit("Too few 👍 votes yet (%d): at least 5." % len(lines))
else:
    lines = [l.strip() for l in open(data, encoding="utf-8") if l.strip()]
opt = torch.optim.AdamW([p for p in model.parameters() if p.requires_grad], lr=float(S["lr"]))
g = torch.Generator().manual_seed(int(S["seed"])); steps = int(S["steps"]); B = int(S["batch"]); start = time.time()
with open(os.path.join(run, "curve.csv"), "w") as curve, open(os.path.join(run, "samples.txt"), "w") as samples:
    curve.write("step,learning_loss,testing_loss\n")
    for step in range(1, steps + 1):
        pick = [lines[i] for i in torch.randint(len(lines), (B,), generator=g).tolist()]
        enc = tok(pick, return_tensors="pt", padding=True, truncation=True, max_length=int(S["block"])).to(dev)
        loss = model(**enc, labels=enc["input_ids"]).loss
        opt.zero_grad(); loss.backward(); opt.step()
        if step % max(1, steps // 20) == 0 or step == steps:
            curve.write("%d,%.4f,\n" % (step, loss.item())); curve.flush(); print("step %d: learning %.3f" % (step, loss.item()), flush=True)
        if step % max(1, steps // 5) == 0:
            out = model.generate(**tok([lines[0][:40]], return_tensors="pt").to(dev), max_new_tokens=40, do_sample=False)
            samples.write("== step %d ==\n%s\n" % (step, tok.decode(out[0], skip_special_tokens=True))); samples.flush()
model.save_pretrained(os.path.join(run, "adapter"))
open(os.path.join(run, "results.txt"), "w").write("final_learning_loss=%.4f\nseconds=%.0f\nmethod=%s\n" % (loss.item(), time.time() - start, S["method"]))
print("done")
