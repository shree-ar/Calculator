# Exam Prep Planner

A small C program that tells a student how many hours they need to study before an exam, and whether they can still make it: **ON TRACK**, **TIGHT** or **AT RISK**.

I built it because I arrived late to university this semester and had to catch up on a whole course before the exam. It works for any student who is behind or just wants to plan.

The project is also my practice of the full DevOps chain from the course: the same program runs **directly in C**, inside **Docker**, in **Kubernetes**, is tested automatically by **GitHub Actions**, and can be used from a **web page**.

```
C program  ->  Docker image  ->  Kubernetes Jobs  ->  GitHub Actions  ->  Website
```

---

## 1. The idea

| Input | Meaning | Allowed values |
|---|---|---|
| 1. ECTS credits | how big the course is | more than 0 (e.g. 7.5) |
| 2. Course weeks | how long the course is | at least 1 (e.g. 14) |
| 3. Weeks behind | weeks of material not studied yet | 0 to course weeks (e.g. 11) |
| 4. Free hours per day | time you can study each day | more than 0, at most 24 |
| 5. Days to exam | days left | at least 1 |
| 6. Goal | 1 = just pass, 2 = solid grade, 3 = top grade | 1, 2 or 3 |

**How it calculates (my own rules):**

1. Course hours = ECTS x 25 (in Europe 1 ECTS = 25 hours of work)
2. Hours still to study = course hours x weeks behind / course weeks
3. Realistic hours = that x goal % (just pass 30%, solid 60%, top 100%), because nobody really studies every single hour before an exam
4. Hours per day = realistic hours / days to exam
5. Workload = hours per day / free hours per day
6. Verdict: workload up to 70% = **ON TRACK**, up to 100% = **TIGHT**, more = **AT RISK**

**Exit codes** (how Docker, Kubernetes and the tests know if it worked):

| Code | Meaning |
|---|---|
| 0 | worked |
| 1 | wrong number of inputs, or an input is not a number |
| 2 | a value is out of range (e.g. 50 free hours a day) |

---

## 2. Files in this repository

| File | Role |
|---|---|
| `examprep.c` | the program: checks the inputs, calculates the plan, prints it |
| `test_examprep.c` | 13 unit tests for the calculation functions |
| `Dockerfile` | builds the image; runs the unit tests while building |
| `test.sh` | 10 end-to-end tests that run the Docker image |
| `Job.yaml` | Kubernetes Job with correct inputs, runs 3 pods at once |
| `Job-bad.yaml` | Kubernetes Job with a bad input, must fail |
| `CronJob.yaml` | runs the plan automatically every day at 08:00 |
| `server.py` | small web server, runs the Docker image for the web page |
| `index.html` | the web page (form + coloured result) |
| `test-web.sh` | 6 tests for the website |
| `.github/workflows/ci.yml` | pipeline: lint, unit tests, Docker tests, Kubernetes tests, publish |
| `.github/workflows/ci-website.yml` | pipeline that tests the website |
| `.gitignore` | tells Git not to upload compiled programs |

---

## 3. Level 0: Git

**What it is:** Git saves snapshots (commits) of the code. GitHub stores them online so the code is backed up, shared and can be tested automatically.

```
git add .                       # choose the changed files
git commit -m "message"         # save a snapshot
git push                        # upload it to GitHub
```

---

## 4. Level 1: Run it directly in C

**What it is:** `gcc` turns the C code into a program the computer can run.

```
gcc -o examprep examprep.c
./examprep 7.5 14 11 4 30 2
```

Output:

```
Hours to study:  88.4 h (goal: solid grade)
Per day:         2.9 h of your 4.0 free hours
Workload:        [#######---] 74%
Verdict:         TIGHT
Tip:             No days off. Cover the key topics first.
```

Run `./examprep` with no numbers and it asks the six questions one by one instead.

Try a bad input: `./examprep abc 14 11 4 30 2` prints `Error: credits must be a number.` and exits with code 1.

**Unit tests** (check every calculation step on its own):

```
gcc -o test_examprep test_examprep.c && ./test_examprep
```

---

## 5. Level 2: Docker

**What it is:** Docker packs the program and everything it needs into an **image** (a sealed box). A **container** is that box running. It works the same on any computer, which ends the "it works on my laptop" problem.

My Dockerfile has **two stages**:
1. A big `gcc` image compiles the program and **runs the unit tests**. If a test fails, the build stops.
2. Only the finished program is copied into an empty `scratch` image, so the final image is tiny. It runs as a normal user (not root) for safety.

```
docker build -t examprep:1.0 .                 # build the image
docker run --rm examprep:1.0 7.5 14 11 4 30 2  # run it
docker images examprep:1.0                     # see how small it is
sh test.sh                                     # 10 end-to-end tests
```

`test.sh` runs the real container with 5 good inputs (checks the output) and 5 bad inputs (checks that they are refused).

---

## 6. Level 3: Kubernetes

**What it is:** Kubernetes is a "manager" that runs containers for you. A **pod** runs a container. A **Job** runs a task until it finishes. A **CronJob** creates Jobs on a schedule. `minikube` is a small Kubernetes cluster on my laptop and `kubectl` is how I talk to it.

```
minikube start --driver=docker
minikube image load examprep:1.0         # copy my image into minikube

kubectl apply -f Job.yaml                # good Job: 3 pods at the same time
kubectl get pods                         # see the 3 pods
kubectl logs job/examprep-job            # read the plan

kubectl apply -f Job-bad.yaml            # bad Job: "abc" as credits
kubectl get jobs                         # examprep-bad-job shows Failed
kubectl logs job/examprep-bad-job        # read the error

kubectl apply -f CronJob.yaml            # every day at 08:00
kubectl create job examprep-manual --from=cronjob/examprep-cron   # run it now
kubectl logs job/examprep-manual

kubectl delete -f Job.yaml -f Job-bad.yaml -f CronJob.yaml        # clean up
kubectl delete job examprep-manual
```

`backoffLimit: 0` means a failed Job is not retried, so it shows **Failed** right away. `completions: 3` with `parallelism: 3` makes one Job run three pods at once.

---

## 7. Level 4: GitHub Actions (CI/CD)

**What it is:** CI/CD means that every `git push` automatically checks, builds and tests the code on GitHub's computers, so a mistake is caught before anyone uses it.

`ci.yml` has 4 jobs that run one after another (`needs:` sets the order):

1. **lint-and-unit-test**: hadolint checks the Dockerfile, then the C unit tests run
2. **build-and-test**: builds the Docker image and runs `test.sh`, saves the results as an artifact
3. **kubernetes-test**: starts minikube, runs the good Job (must complete), the bad Job (must fail) and the CronJob
4. **publish**: only on `main`, uploads the image to GitHub Packages (`ghcr.io/shree-ar/examprep`)

`ci-website.yml` builds the image, starts `server.py` and runs `test-web.sh`.

See the results in the **Actions** tab of the repository.

---

## 8. Level 5: The website

**What it is:** a normal person should not have to type commands. The page sends the six values to `server.py`, which runs `docker run --rm examprep:1.0 ...` and sends the answer back. The page shows the verdict in green, orange or red with a workload bar.

```
docker build -t examprep:1.0 .
python3 server.py
```

Open http://localhost:8000. In a second terminal, test it:

```
sh test-web.sh
```

---

## 9. Testing summary

| Type | File | How many | What it checks |
|---|---|---|---|
| Unit tests (inside Docker build) | `test_examprep.c` | 13 | each calculation step, the verdict borders 70% and 100% |
| End-to-end tests (bash) | `test.sh` | 10 | the real container: 5 correct plans, 5 refused inputs |
| Website tests | `test-web.sh` | 6 | page loads, 3 plans, 2 refused inputs |
| Kubernetes tests | `ci.yml` | 3 | good Job completes, bad Job fails, CronJob runs |

---

## 10. Troubleshooting

- **`brew: command not found`** after installing Homebrew: run the "Next steps" lines it prints, to add Homebrew to the PATH.
- **`no such file or directory: cd~/folder`**: `cd` needs a space after it.
- **`Cannot connect to the Docker daemon`**: open Docker Desktop and wait until it is running.
- **`ErrImagePull` in Kubernetes**: the image is not inside minikube. Run `minikube image load examprep:1.0` again after every rebuild.
- **A Job cannot be changed**: delete it first with `kubectl delete -f Job.yaml`, then apply it again.
