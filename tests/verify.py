"""Запускать при работающем локальном сервере. Нужен Python 3.9+."""
import json, secrets, urllib.request, urllib.error
url = 'http://127.0.0.1:8080'
count = 0
def call(path, code=200, token='', data=None, method=None):
    global count
    headers = {'Content-Type': 'application/json'}
    if token: headers['Authorization'] = 'Bearer ' + token
    if isinstance(data, dict): data = json.dumps(data)
    if data is not None: data = data.encode()
    path = path if path == '/health' else '/api/v1.1/' + path
    req = urllib.request.Request(url + path, data, headers, method=method)
    try: resp = urllib.request.urlopen(req,timeout=10)
    except urllib.error.HTTPError as error: resp = error
    with resp:
        value = json.load(resp)
        print(req.get_method(), path, resp.status)
        if resp.status != code: raise AssertionError((code,resp.status,path))
    count += 1
    return value

def login(user):
    return call('auth/login',data=dict(username=user,password=user))['token']

def test():
    assert call('/health')['status']=='ok'
    call('counters')
    account = 'demo_'+secrets.token_hex(5)
    body = dict(username=account,password=account)
    call('auth/register',data=body)
    call('auth/register',409,data=body)
    call('auth/login',401,data=dict(username=account,password='wrong'))
    u = login(account)
    a = login('admin1')
    assert call('auth/profile',200,u)['username']==account
    call('auth/refresh',200,u,{})
    call('auth/users',403,u)
    call('auth/users',200,a)
    call('admin/stats',200,a)
    call('admin/run-tests',403,u)
    for path in ['admin/run-tests','admin/run-tests-individual']:
        result = call(path,200,a)
        assert result['passed']==result['total_tests']==20
    call('admin/run-tests-individual',403,u)
    call('admin/run-tests-individual',401)
    calc='works/calc-individual'
    hist='works/history-individual'
    sample=dict(op='interval',start='2024-01-31',end='2024-03-01')
    call(calc,401,'',sample)
    call(calc,401,'bad',sample)
    call(hist,401)
    assert call(hist,200,u)==[]
    before = call(hist,200,a)
    assert call(calc,200,u,sample)==dict(op='interval',years=0,months=1,days=1,total_days=30)
    assert call(calc,200,u,dict(start='2008-07-13',op='age',end='2026-07-14'))==dict(op='age',years=18,months=0,days=1,total_days=6575)
    assert call(calc,200,u,dict(op='add_days',start='2025-12-31',days=1))['date']=='2026-01-01'
    for bad in [{}, dict(sample,start='2026-02-29'), dict(sample,end='2024-01-30'),
                dict(sample,end='0000-01-01'),dict(sample,op='xyz'), dict(sample,extra=True),
                dict(sample,start='01.01.1900'),dict(sample,end='1900-02-29'),
                '{"op":"age","start":"2024-01-01","end":"2025-01-01",}',
                json.dumps(sample)+'x', ' '*257+json.dumps(sample),
                '{"op":"add_days","start":"2024-01-01","days":01}',
                '{"op":"age","end":"2024-01-01","end":"2024-01-02"}'] + [
                dict(op='add_days',start='9999-12-31',days=x)
                for x in [-1,1,1.5,'1',False,None,10**24]]:
        assert 'error' in call(calc,400,u,bad)
    call(hist+'?limit=-1',400,u)
    assert call(hist,200,a)==before
    assert len(call(hist,200,u))==3
    latest=call(hist+'?limit=1',200,u)
    assert len(latest)==1 and latest[0]['result']['date']=='2026-01-01'
    assert not any('op' in row['result'] for row in call('history'))
    assert call('works/calc',200,u,dict(data=[1,2,3]))['mean']==2
    assert len(call('works/history',200,u))==1 and len(call(hist,200,u))==3
    call('auth/users/password',200,u,dict(new_password='changed_demo_pwd'),method='PUT')
    call('auth/logout',200,u,{})
    call(hist,401,u)
    call('auth/users',200,a,dict(username=account),method='DELETE')
    call('auth/logout',200,a,{})
    print('OK:', count, 'HTTP responses, 20 calendar and 20 server tests')
if __name__=='__main__': test()
