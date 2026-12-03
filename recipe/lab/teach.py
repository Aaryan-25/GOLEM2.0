# The Lab's teacher -> student (distillation): a big brain's guesses for each next piece of text are what a
# small brain learns to copy (both must split text the same way: the same family, e.g. Qwen 7B -> Qwen 0.5B).
# Use: python teach.py RUN-FOLDER   settings: teacher=FOLDER, brain=FOLDER (the student), data=FILE,
#      steps, lr, seed, batch, block, warmth (how soft the teacher's guesses are, 2 by default)
# Writes curve.csv, samples.txt, the student (student/), results.txt.
import os, sys, time
import torch, torch.nn.functional as F
from transformers import AutoModelForCausalLM, AutoTokenizer
run = sys.argv[1]; S = {"steps": "200", "lr": "0.00005", "seed": "1", "batch": "2", "block": "256", "warmth": "2"}
for line in open(os.path.join(run, "settings.txt")):
    if "=" in line and not line.startswith("#"): k, v = line.strip().split("=", 1); S[k] = v
torch.manual_seed(int(S["seed"])); dev = "cuda" if torch.cuda.is_available() else "cpu"
tok = AutoTokenizer.from_pretrained(S["brain"]); tok.pad_token = tok.pad_token or tok.eos_token
if AutoTokenizer.from_pretrained(S["teacher"]).get_vocab() != tok.get_vocab():
    sys.exit("The teacher and the student split text differently: pick two brains of the same family.")
teacher = AutoModelForCausalLM.from_pretrained(S["teacher"], torch_dtype=torch.float16 if dev == "cuda" else torch.float32).to(dev).eval()
student = AutoModelForCausalLM.from_pretrained(S["brain"]).to(dev).train()
data = S["data"] if os.path.isabs(S["data"]) else os.path.join(run, S["data"])
lines = [l.strip() for l in open(data, encoding="utf-8") if l.strip()]
opt = torch.optim.AdamW(student.parameters(), lr=float(S["lr"])); w = float(S["warmth"])
g = torch.Generator().manual_seed(int(S["seed"])); steps = int(S["steps"]); B = int(S["batch"]); start = time.time()
with open(os.path.join(run, "curve.csv"), "w") as curve, open(os.path.join(run, "samples.txt"), "w") as samples:
    curve.write("step,learning_loss,testing_loss\n")
    for step in range(1, steps + 1):
        pick = [lines[i] for i in torch.randint(len(lines), (B,), generator=g).tolist()]
        enc = tok(pick, return_tensors="pt", padding=True, truncation=True, max_length=int(S["block"])).to(dev)
        with torch.no_grad(): t = teacher(**enc).logits.float()
        s = student(**enc).logits
        mask = enc["attention_mask"].unsqueeze(-1)
        loss = (F.kl_div(F.log_softmax(s / w, -1), F.softmax(t / w, -1), reduction="none") * mask).sum() / mask.sum() * w * w
        opt.zero_grad(); loss.backward(); opt.step()
        if step % max(1, steps // 20) == 0 or step == steps:
            curve.write("%d,%.4f,\n" % (step, loss.item())); curve.flush(); print("step %d: copying the teacher %.3f" % (step, loss.item()), flush=True)
        if step % max(1, steps // 5) == 0:
            out = student.generate(**tok([lines[0][:40]], return_tensors="pt").to(dev), max_new_tokens=40, do_sample=False)
            samples.write("== step %d ==\n%s\n" % (step, tok.decode(out[0], skip_special_tokens=True))); samples.flush()
student.save_pretrained(os.path.join(run, "student")); tok.save_pretrained(os.path.join(run, "student"))
open(os.path.join(run, "results.txt"), "w").write("final_learning_loss=%.4f\nseconds=%.0f\nmethod=teacher\n" % (loss.item(), time.time() - start))
print("done")
