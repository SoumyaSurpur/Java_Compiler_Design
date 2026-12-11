/* Java Compiler - selected program + serial/parallel execution */

(function () {
  'use strict';

  var PHASE_INFO = {
    '1': { title: 'Phase 1 - Scanner (tokens)' },
    '2': { title: 'Phase 2 - Parser (BNF + AST)' },
    '3': { title: 'Phase 3 - Semantic analysis (symbol table)' },
    '4': { title: 'Phase 4 - Three-address code' },
    '5': { title: 'Phase 5 - Optimizer' },
    '6': { title: 'Phase 6 - Bytecode' },
    '7': { title: 'Phase 7 - Program output' },
    'combined': { title: 'Combined - all phases' }
  };

  var codeEl = document.getElementById('code');
  var sampleEl = document.getElementById('sample');
  var runEl = document.getElementById('runJvm');
  var statusEl = document.getElementById('status');
  var outEl = document.getElementById('out');
  var outTitleEl = document.getElementById('outTitle');
  var copyBtn = document.getElementById('copyBtn');
  var runSelectedBtn = document.getElementById('runSelectedBtn');

  var buttons = Array.prototype.slice.call(
    document.querySelectorAll('[data-phase]')
  );

  var compiled = null;
  var compiling = null;
  var activePhase = '1';

  function text(value) {
    return value == null ? '' : String(value);
  }

  function trim(value) {
    return text(value).replace(/\s+$/, '');
  }

  function section(title, body) {
    return '===== ' + title + ' =====\n' +
      (trim(body) || '(no output)');
  }

  function phaseText(result, phase) {
    var p = result.phases || {};

    if (phase === '1') return trim(p.tokens);

    if (phase === '2') {
      return section('BNF RULES (53 total)', p.bnf) + '\n\n' +
        section('ABSTRACT SYNTAX TREE', p.ast);
    }

    if (phase === '3') return trim(p.sem);
    if (phase === '4') return trim(p.ir);

    if (phase === '5') {
      return section('OPTIMIZED THREE-ADDRESS CODE', p.optIr) +
        '\n\n' + section('OPTIMIZATION REPORT', p.optReport);
    }

    if (phase === '6') {
      return section('TYPED IR (input to the ASM backend)', p.tir) +
        '\n\n' + section('JVM BYTECODE (javap)', p.bytecode);
    }

    if (phase === '7') return runOutput(result);

    return combinedText(result);
  }

  function runOutput(result) {
    var status = text(result.metrics && result.metrics.jvmStatus);

    if (!result.ran) {
      return 'The JVM was not run for this compile.\n' +
        'Tick "Run on JVM" and click a phase button again.';
    }

    if (/SKIPPED/i.test(status)) {
      return 'The class has no main method, so there was nothing for the JVM to run.\n' +
        '(' + status + ')';
    }

    var output = trim(result.phases && result.phases.output);

    return output || 'The program ran successfully but printed nothing.';
  }

  function combinedText(result) {
    var p = result.phases || {};
    var parts = [];
    var issues = result.errors || [];

    if (issues.length) {
      parts.push(section('COMPILER DIAGNOSTICS', issues.join('\n')));
    }

    parts.push(
      section('PHASE 1: SCANNER (TOKENS)', p.tokens),
      section('PHASE 2: PARSER - BNF RULES', p.bnf),
      section('PHASE 2: PARSER - ABSTRACT SYNTAX TREE', p.ast),
      section('PHASE 3: SEMANTIC ANALYSIS - SYMBOL TABLE', p.sem),
      section('PHASE 4: THREE-ADDRESS CODE (TAC)', p.ir),
      section('PHASE 5: OPTIMIZED TAC', p.optIr),
      section('PHASE 5: OPTIMIZATION REPORT', p.optReport),
      section('PHASE 6: TYPED IR (ASM INPUT)', p.tir),
      section('PHASE 6: JVM BYTECODE (JAVAP)', p.bytecode),
      section('PHASE 7: PROGRAM OUTPUT', p.output),
      section('PIPELINE SUMMARY', p.combined)
    );

    return parts.join('\n\n');
  }

  function phaseHasOutput(result, phase) {
    var p = result.phases || {};

    if (phase === '1') return !!trim(p.tokens);
    if (phase === '2') return !!trim(p.bnf) || !!trim(p.ast);
    if (phase === '3') return !!trim(p.sem);
    if (phase === '4') return !!trim(p.ir);
    if (phase === '5') return !!trim(p.optIr) || !!trim(p.optReport);
    if (phase === '6') return !!trim(p.bytecode) || !!trim(p.tir);

    return true;
  }

  function diagnosticsText(result) {
    var issues = result.errors || [];

    if (!issues.length) {
      return 'This phase produced no output.\n' +
        'Click Combined (all phases) to see what ran.';
    }

    return 'The compiler stopped before this phase.\n\n' +
      issues.join('\n');
  }

  function currentKey() {
    return JSON.stringify({
      code: codeEl.value,
      run: runEl.checked
    });
  }

  function setStatus(message, tone) {
    statusEl.textContent = message;
    statusEl.className = 'status' + (tone ? ' ' + tone : '');
  }

  function setBusy(busy) {
    buttons.forEach(function (button) {
      button.disabled = busy;
    });

    if (runSelectedBtn) {
      runSelectedBtn.disabled = busy;
    }
  }

  function showError(message) {
    outTitleEl.textContent = 'Error';
    outEl.textContent = message;
  }

  function normalizeErrors(data) {
    var errors = (data.errors || []).slice();
    var log = text(data.log);
    var pattern = /^Parse error at line (\d+):\s*(.*)$/gm;
    var match;
    var parsed = [];

    while ((match = pattern.exec(log)) !== null) {
      parsed.push('[Line ' + match[1] + '] ERROR: ' + match[2]);
    }

    if (parsed.length) {
      errors = errors.filter(function (line) {
        return line !== '[!] Parse failed. Aborting pipeline.';
      });

      parsed.forEach(function (line) {
        if (errors.indexOf(line) < 0) errors.unshift(line);
      });
    }

    data.errors = errors;
    return data;
  }

  function compile() {
    var key = currentKey();

    if (compiled && compiled.key === key) {
      return Promise.resolve(compiled.result);
    }

    if (compiling) return compiling;

    setStatus('Compiling selected program...', '');
    setBusy(true);

    compiling = fetch('/api/compile', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        code: codeEl.value,
        run: runEl.checked
      })
    }).then(function (response) {
      return response.json().catch(function () {
        return { error: 'The server sent an invalid response.' };
      }).then(function (data) {
        if (!response.ok) {
          throw new Error(data.error || ('Server error ' + response.status));
        }

        compiled = {
          key: key,
          result: normalizeErrors(data)
        };

        return compiled.result;
      });
    }).finally(function () {
      compiling = null;
      setBusy(false);
    });

    return compiling;
  }

  function summarize(result) {
    var issues = result.errors || [];
    var line = 'Compiled in ' + result.durationMs + ' ms.';

    if (result.className) {
      line += ' Class: ' + result.className + '.';
    }

    if (!result.ok) {
      var primary = null;

      for (var i = 0; i < issues.length; i++) {
        if (/ERROR:/.test(issues[i])) {
          primary = issues[i];
          break;
        }
      }

      if (!primary) {
        primary = issues.length ? issues[0] : 'One or more phases failed.';
      }

      setStatus('Finished with errors. ' + primary, 'error');
    } else if (issues.length) {
      setStatus(line + ' ' + issues.length + ' warning(s): ' + issues[0], 'error');
    } else {
      setStatus(line, 'ok');
    }
  }

  function showPhase(phase) {
    if (!PHASE_INFO[phase]) phase = '1';

    activePhase = phase;

    if (!codeEl.value.trim()) {
      setStatus('Please select or paste a Java program first.', 'error');
      showError('The editor is empty.');
      return Promise.resolve();
    }

    return compile().then(function (result) {
      summarize(result);
      outTitleEl.textContent = PHASE_INFO[phase].title;

      var body;

      if (phase !== '7' && phase !== 'combined' &&
          !phaseHasOutput(result, phase)) {
        body = diagnosticsText(result);
      } else {
        body = phaseText(result, phase);
      }

      outEl.textContent = body || '(this phase produced no output)';
      outEl.scrollTop = 0;
    }).catch(function (error) {
      setStatus('Could not compile: ' + error.message, 'error');
      showError('Could not compile:\n\n' + error.message);
    });
  }

  function runSelected() {
    if (!codeEl.value.trim()) {
      setStatus('Select a Java sample or paste a program first.', 'error');
      showError('No Java program selected.');
      return;
    }

    compiled = null;
    showPhase('7');
  }

  if (runSelectedBtn) {
    runSelectedBtn.addEventListener('click', runSelected);
  }

  buttons.forEach(function (button) {
    button.addEventListener('click', function () {
      showPhase(button.getAttribute('data-phase'));
    });
  });

  function copyText(value, button) {
    function done() {
      button.textContent = 'Copied';

      setTimeout(function () {
        button.textContent = 'Copy';
      }, 1200);
    }

    function fallback() {
      var area = document.createElement('textarea');
      area.value = value;
      document.body.appendChild(area);
      area.select();

      try {
        document.execCommand('copy');
      } catch (e) {
        // Ignore clipboard fallback errors.
      }

      document.body.removeChild(area);
      done();
    }

    if (navigator.clipboard && navigator.clipboard.writeText) {
      navigator.clipboard.writeText(value).then(done, fallback);
    } else {
      fallback();
    }
  }

  copyBtn.addEventListener('click', function () {
    copyText(outEl.textContent, copyBtn);
  });

  document.addEventListener('keydown', function (event) {
    if ((event.ctrlKey || event.metaKey) && event.key === 'Enter') {
      event.preventDefault();
      showPhase(activePhase);
    }
  });

  // ---------------------------------------------------------
  // SERIAL AND PARALLEL EXECUTION - ALL SAMPLE PROGRAMS
  // ---------------------------------------------------------

  var serialRunBtn = document.getElementById('serialRunBtn');
  var parallelRunBtn = document.getElementById('parallelRunBtn');
  var batchStatusEl = document.getElementById('batchStatus');
  var batchOutEl = document.getElementById('batchOut');
  var batchOutTitleEl = document.getElementById('batchOutTitle');
  var copyBatchBtn = document.getElementById('copyBatchBtn');

  function setBatchStatus(message, tone) {
    if (!batchStatusEl) return;

    batchStatusEl.textContent = message;
    batchStatusEl.className = 'status' + (tone ? ' ' + tone : '');
  }

  function setBatchBusy(busy) {
    if (serialRunBtn) serialRunBtn.disabled = busy;
    if (parallelRunBtn) parallelRunBtn.disabled = busy;
  }

  function runBatch(mode) {
    if (!batchOutEl || !serialRunBtn || !parallelRunBtn) {
      return;
    }

    var label = mode === 'parallel' ? 'Parallel' : 'Serial';

    setBatchBusy(true);
    setBatchStatus(label + ' execution is running. Please wait...', '');
    batchOutTitleEl.textContent = label + ' execution output';
    batchOutEl.textContent = 'Starting ' + label.toLowerCase() +
      ' execution...\n';

    fetch('/api/batch-run', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json'
      },
      body: JSON.stringify({
        mode: mode
      })
    }).then(function (response) {
      return response.json().catch(function () {
        return { error: 'The server sent an invalid response.' };
      }).then(function (data) {
        if (!response.ok) {
          throw new Error(data.error || ('Server error ' + response.status));
        }

        return data;
      });
    }).then(function (data) {
      var duration = Number(data.durationMs || 0);

      batchOutEl.textContent = data.log ||
        '(The execution script produced no output.)';

      batchOutEl.scrollTop = 0;

      if (data.ok) {
        setBatchStatus(
          label + ' execution completed successfully in ' +
          (duration / 1000).toFixed(2) + ' seconds.',
          'ok'
        );
      } else {
        setBatchStatus(
          label + ' execution finished with errors. Exit code: ' +
          data.exitCode + '.',
          'error'
        );
      }
    }).catch(function (error) {
      batchOutEl.textContent =
        'Could not run ' + label.toLowerCase() +
        ' execution.\n\n' + error.message;

      setBatchStatus('Execution failed: ' + error.message, 'error');
    }).finally(function () {
      setBatchBusy(false);
    });
  }

  if (serialRunBtn) {
    serialRunBtn.addEventListener('click', function () {
      runBatch('serial');
    });
  }

  if (parallelRunBtn) {
    parallelRunBtn.addEventListener('click', function () {
      runBatch('parallel');
    });
  }

  if (copyBatchBtn && batchOutEl) {
    copyBatchBtn.addEventListener('click', function () {
      copyText(batchOutEl.textContent, copyBatchBtn);
    });
  }

  // ---------------------------------------------------------
  // CUSTOM PARALLEL EXECUTION - SELECT EXACTLY FOUR PROGRAMS
  // ---------------------------------------------------------

  var customSampleList = document.getElementById('customSampleList');
  var customSelectionCount = document.getElementById('customSelectionCount');
  var customParallelBtn = document.getElementById('customParallelBtn');
  var customParallelStatus = document.getElementById('customParallelStatus');
  var customParallelResults = document.getElementById('customParallelResults');

  var selectedCustomPrograms = [];

  function updateCustomSelection() {
    if (!customSampleList || !customSelectionCount || !customParallelBtn) {
      return;
    }

    var count = selectedCustomPrograms.length;

    customSelectionCount.textContent = count + ' of 4 selected';
    customParallelBtn.disabled = count !== 4;

    var checkboxes = customSampleList.querySelectorAll('input[type="checkbox"]');

    checkboxes.forEach(function (checkbox) {
      checkbox.disabled = count >= 4 && !checkbox.checked;
    });
  }

  function addCustomSample(sample) {
    if (!customSampleList || sample.group !== 'samples') return;

    var label = document.createElement('label');
    label.className = 'custom-sample-option';

    var checkbox = document.createElement('input');
    checkbox.type = 'checkbox';
    checkbox.value = sample.path;

    var name = document.createElement('span');
    name.textContent = sample.name;

    checkbox.addEventListener('change', function () {
      if (checkbox.checked) {
        if (selectedCustomPrograms.length >= 4) {
          checkbox.checked = false;
          return;
        }

        selectedCustomPrograms.push(sample.path);
      } else {
        selectedCustomPrograms = selectedCustomPrograms.filter(function (path) {
          return path !== sample.path;
        });
      }

      updateCustomSelection();
    });

    label.appendChild(checkbox);
    label.appendChild(name);
    customSampleList.appendChild(label);
  }

  function displayCustomResults(results) {
    if (!customParallelResults) return;

    customParallelResults.textContent = '';

    results.forEach(function (result) {
      var card = document.createElement('div');
      card.className = 'custom-result-card';

      var heading = document.createElement('h3');
      heading.textContent = result.name || 'Java program';

      var status = document.createElement('p');
      status.className = 'status ' +
        (result.status === 'PASS' ? 'ok' : 'error');
      status.textContent =
        result.status + ' | ' + (result.durationMs || 0) + ' ms';

      var output = document.createElement('pre');
      output.textContent =
        result.output || result.log || '(No output produced.)';

      card.appendChild(heading);
      card.appendChild(status);
      card.appendChild(output);

      customParallelResults.appendChild(card);
    });
  }

  function runCustomParallel() {
    if (!customParallelStatus || !customParallelBtn) return;

    if (selectedCustomPrograms.length !== 4) {
      customParallelStatus.textContent =
        'Please select exactly four Java programs.';
      return;
    }

    customParallelBtn.disabled = true;
    customParallelStatus.textContent =
      'Running four selected programs simultaneously...';
    customParallelStatus.className = 'status';

    customParallelResults.textContent = 'Execution in progress...';

    fetch('/api/parallel-selected', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json'
      },
      body: JSON.stringify({
        files: selectedCustomPrograms.slice()
      })
    }).then(function (response) {
      return response.json().then(function (data) {
        if (!response.ok) {
          throw new Error(data.error || 'Parallel execution failed.');
        }

        return data;
      });
    }).then(function (data) {
      var results = data.results || [];
      displayCustomResults(results);

      var passed = results.filter(function (result) {
        return result.status === 'PASS';
      }).length;

      customParallelStatus.textContent =
        passed + ' of 4 programs passed.';
      customParallelStatus.className =
        'status ' + (passed === 4 ? 'ok' : 'error');
    }).catch(function (error) {
      customParallelResults.textContent =
        'Execution error: ' + error.message;

      customParallelStatus.textContent =
        'Custom parallel execution failed.';
      customParallelStatus.className = 'status error';
    }).finally(function () {
      updateCustomSelection();
    });
  }

  if (customParallelBtn) {
    customParallelBtn.addEventListener('click', runCustomParallel);
  }

  // ---------------------------------------------------------
  // SAMPLE LOADING
  // ---------------------------------------------------------

  function loadSamples() {
    return fetch('/api/samples', {
      cache: 'no-store'
    }).then(function (response) {
      if (!response.ok) {
        throw new Error('HTTP ' + response.status);
      }

      return response.json();
    }).then(function (samples) {
      samples.forEach(function (sample) {
        var option = document.createElement('option');

        option.value = sample.path;
        option.textContent =
          (sample.group === 'demo' ? 'Demo: ' : '') + sample.name;

        sampleEl.appendChild(option);

        addCustomSample(sample);
      });

      updateCustomSelection();
      setStatus('Ready. Select a sample or paste Java code.', '');
    }).catch(function () {
      setStatus(
        'Server not reachable. Start it with start_web.bat, then reload this page.',
        'error'
      );
    });
  }

  sampleEl.addEventListener('change', function () {
    var path = sampleEl.value;

    if (!path) return;

    fetch('/api/source?file=' + encodeURIComponent(path), {
      cache: 'no-store'
    }).then(function (response) {
      return response.json().then(function (data) {
        if (!response.ok) {
          throw new Error(data.error || 'Could not load sample');
        }

        return data;
      });
    }).then(function (data) {
      codeEl.value = data.code;
      compiled = null;

      setStatus(
        'Loaded ' + path + '. Click Run Selected Program to execute only this program.',
        ''
      );

      outTitleEl.textContent = 'Output';
      outEl.textContent = 'Click Run Selected Program to execute this sample.';
    }).catch(function (error) {
      setStatus('Could not load sample: ' + error.message, 'error');
    });
  });

  loadSamples();

})();